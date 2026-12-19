#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_write_commands.h"
// ============================================================================
// Escrita de EPC e senhas. Os frames sao montados com ReaderFrame e enviados pela
// fila (nunca colidem com um inventario em andamento).
// is_auto = true: escrita automatica por prefixo (sem mensagens de erro e sem
// duplicar o mesmo comando na fila).
// ============================================================================

class reader_write_commands : public reader_tag_ops
{
public:
    // Write tag using EPC or TID with optional mask
    bool write_tag(String new_epc, String password, String targetType, String mask_bytes = "", bool is_auto = false)
    {
        if (targetType == "epc")
        {
            if (mask_bytes.length() == 0)
                return write_tag_no_filter(new_epc, password, is_auto); // sem EPC atual -> grava sem filtro
            return write_tag_epc(mask_bytes, new_epc, password, is_auto);
        }
        return write_tag_tid(new_epc, password, mask_bytes, is_auto);
    }

    // Grava EPC novo usando TID (12 bytes) como mascara de selecao (Write Data, ENum = 0xff).
    bool write_tag_tid(String new_epc, String password, String mask_bytes, bool is_auto = false)
    {
        if (!validate_new_epc(new_epc, password, is_auto) || !validateHex(mask_bytes, 24))
            return write_rejected(is_auto);

        ReaderFrame frame = build_epc_write_frame("tid", mask_bytes, new_epc, password);
        frame.op_info = "op=write_epc;" + info_target("tid", mask_bytes) + ";new_epc=" + upper(new_epc);
        return enqueue_frame(frame, is_auto, is_auto);
    }

    // Write EPC (filtrando pelo EPC atual)
    bool write_tag_epc(String current_epc, String new_epc, String password, bool is_auto = false)
    {
        // current_epc e o EPC de selecao (ENum). ENum deve ser 1..15 palavras (max 30 hex);
        // vazio e filtro invalido e trava o leitor.
        if (!validate_new_epc(new_epc, password, is_auto) || !tag_target_valid("epc", current_epc))
            return write_rejected(is_auto);

        ReaderFrame frame = build_epc_write_frame("epc", current_epc, new_epc, password);
        frame.op_info = "op=write_epc;" + info_target("epc", current_epc) + ";new_epc=" + upper(new_epc);
        return enqueue_frame(frame, is_auto, is_auto);
    }

    // Write EPC without any filter (comando 0x04: atinge a primeira tag que responder)
    bool write_tag_no_filter(String new_epc, String password, bool is_auto = false)
    {
        if (!validate_new_epc(new_epc, password, is_auto))
            return write_rejected(is_auto);

        const int epc_len = new_epc.length() / 2;
        const int words = (epc_len + 1) / 2;

        ReaderFrame frame(0x04);
        frame.u8((byte)words).hex(password).hex(new_epc);
        frame.op_info = "op=write_epc;target=any;new_epc=" + upper(new_epc);
        return enqueue_frame(frame, is_auto, is_auto);
    }

    // Altera o access password da tag (area Reserved, palavras 2..3).
    bool change_password(String epc, String new_password, String old_password = "00000000")
    {
        if (!validateHex(epc, 24) || !validateHex(new_password, 8) || !validateHex(old_password, 8))
            return op_rejected("TAG_WRITE", "invalid epc/password");

        // Write Data com Adr 0x00: WNum=2, ENum=6, EPC, Mem=0 (reserved), WordPtr=2, nova senha, senha atual
        ReaderFrame frame(0x03, 0x00);
        frame.u8(0x02).u8(0x06).hex(epc).u8(0x00).u8(0x02).hex(new_password).hex(old_password);
        frame.op_info = "op=write_access_password;" + info_target("epc", epc);
        return enqueue_frame(frame);
    }

    // Grava a tag e a protege na mesma chamada. Sequencia (cada passo so roda se o anterior der certo):
    //   1) grava o access password novo (area reserved)              -> #TAG_WRITE:OK
    //   2) grava o EPC novo                                           -> #TAG_WRITE:OK
    //   3..) lock "password" nas areas pedidas (epc, access, user)    -> #LOCK:OK
    // Cada resposta e seguida de #TAG_INFO (tag alvo, passo n/total).
    // Fim: #WRITE_LOCK:OK ou #WRITE_LOCK:ERROR:step=n/m (os passos restantes sao cancelados).
    // areas_mask: bit0 = epc, bit1 = access, bit2 = user.
    // Para desbloquear depois: #lock:<area>;open;<new_pwd>;<tipo>;<alvo>
    bool write_lock(String new_epc, String current_password, String type, String target, String new_password, int areas_mask)
    {
        String error;
        if (new_epc.length() < 2 || new_epc.length() > 30 || (new_epc.length() % 2) != 0 || !validateHex(new_epc, new_epc.length()))
            error = "invalid epc (2..30 hex, even length)";
        else if (!validateHex(current_password, 8) || !validateHex(new_password, 8))
            error = "invalid password (8 hex)";
        else if (new_password == "00000000")
            error = "new password cannot be zero";
        else if (!tag_target_valid(type, target))
            error = "invalid target tag";
        else if (areas_mask < 1 || areas_mask > 7)
            error = "invalid areas (epc, access, user)";
        if (error.length())
            return write_lock_rejected(error);

        const int lock_steps = ((areas_mask & 1) ? 1 : 0) + ((areas_mask & 2) ? 1 : 0) + ((areas_mask & 4) ? 1 : 0);
        const int total = 2 + lock_steps;
        if (reader_tx_queue.size() + total > ReaderTxQueue::DEPTH)
            return write_lock_rejected("reader busy (queue full)");

        // Depois do passo 2 a tag passa a ter o EPC novo: os locks selecionam por ele (ou pelo TID).
        const String lock_target = (type == "epc") ? new_epc : target;
        const String id_info = info_target(type, target);

        String locked;
        if (areas_mask & 1)
            locked += "epc,";
        if (areas_mask & 2)
            locked += "access,";
        if (areas_mask & 4)
            locked += "user,";
        locked.remove(locked.length() - 1);
        const String common = ";new_epc=" + upper(new_epc) + ";locked=" + locked;

        static byte next_job = 0;
        next_job = (next_job >= 250) ? 1 : (next_job + 1);

        int step_no = 0;
        auto queue_step = [&](ReaderFrame frame, const String &action)
        {
            step_no++;
            frame.job_id = next_job;
            frame.job_step = (byte)step_no;
            frame.job_total = (byte)total;
            frame.op_info = "op=write_lock;step=" + String(step_no) + "/" + String(total) + ";action=" + action + ";" + id_info + common;
            return enqueue_frame(frame);
        };

        // 1) access password novo (reserved, palavras 2..3)
        ReaderFrame pwd_frame(0x03);
        pwd_frame.u8(0x02);
        append_target_head(pwd_frame, type, target);
        pwd_frame.u8(0x00).u8(0x02).hex(new_password).hex(current_password);
        append_target_tail(pwd_frame, type, target);
        bool ok = queue_step(pwd_frame, "write_access_password");

        // 2) EPC novo
        if (ok)
            ok = queue_step(build_epc_write_frame(type, target, new_epc, current_password), "write_epc");

        // 3..) locks com o access password novo
        const int areas[3] = {2, 1, 4}; // epc, access, user
        const char *names[3] = {"lock_epc", "lock_access", "lock_user"};
        for (int i = 0; i < 3 && ok; i++)
        {
            if (areas_mask & (1 << i))
                ok = queue_step(build_lock_frame(areas[i], 2, new_password, type, lock_target), names[i]);
        }
        if (!ok)
        {
            reader_tx_queue.drop_job(next_job);
            write_lock_rejected("could not queue sequence");
        }
        return ok;
    }

private:
    static String upper(const String &text)
    {
        String out = text;
        out.toUpperCase();
        return out;
    }

    bool write_lock_rejected(const String &reason)
    {
        myserial.write("#WRITE_LOCK:ERROR:" + reason);
        return false;
    }

    // Frame Write Data (0x03) do EPC novo + PC recalculado. type "epc" filtra pelo EPC atual (target),
    // type "tid" pelo TID. O PC tambem e reescrito para refletir o novo tamanho (evita "sobra" do EPC antigo).
    static ReaderFrame build_epc_write_frame(const String &type, const String &target, const String &new_epc, const String &password)
    {
        const int new_len = new_epc.length() / 2;
        const int new_words = (new_len + 1) / 2;
        const int wnum = new_words + 1; // PC + EPC
        const uint16_t pc_value = (uint16_t)((new_words & 0x1F) << 11);

        ReaderFrame frame(0x03);
        frame.u8((byte)wnum);
        append_target_head(frame, type, target);
        frame.u8(0x01).u8(0x01).u16(pc_value).hex(new_epc);
        if (new_len % 2)
            frame.u8(0x00); // Wdt precisa de palavras inteiras
        frame.hex(password);
        append_target_tail(frame, type, target);
        return frame;
    }

    bool validate_new_epc(const String &new_epc, const String &password, bool is_auto)
    {
        if (new_epc.length() == 0 || (new_epc.length() % 2) != 0 || !validateHex(new_epc, new_epc.length()))
            return false;
        if (!validateHex(password, 8))
            return false;
        const int new_words = (new_epc.length() / 2 + 1) / 2;
        return new_words >= 1 && new_words <= 31;
    }

    bool write_rejected(bool is_auto)
    {
        if (!is_auto)
            myserial.write("#TAG_WRITE:ERROR:invalid parameters");
        return false;
    }
};
