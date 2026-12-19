#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_tag_ops.h"
// ============================================================================
// Operacoes genericas sobre tags (Gen2): ler, escrever bloco, lock, kill e erase.
//
// Selecao da tag alvo:
//   type "epc" -> filtra pelo EPC atual (2..30 hex). Campo ENum + EPC no frame.
//   type "tid" -> filtra pelo TID (24 hex) usando mascara (ENum = 0xFF e a mascara
//                 vai ao final do frame, depois do password).
// Todas as operacoes entram na fila de envio e o resultado chega de forma assincrona
// em reader_serial.h (#READ_DATA, #TAG_WRITE, #LOCK, #KILL, #ERASE).
// ============================================================================

class reader_tag_ops : public virtual commands_reader
{
public:
    // Texto de identificacao da tag alvo: "target=tid;tid=E280..." (nunca inclui senhas).
    static String info_target(const String &type, const String &value)
    {
        String hex = value;
        hex.toUpperCase();
        return "target=" + type + ";" + type + "=" + hex;
    }

    static String info_range(byte mem, int addr, int words)
    {
        return String(";mem=") + reader_mem_name(mem) + ";addr=" + String(addr) + ";words=" + String(words);
    }

    static const char *lock_area_name(int area)
    {
        static const char *names[] = {"kill", "access", "epc", "tid", "user"};
        return (area >= 0 && area <= 4) ? names[area] : "?";
    }

    static const char *lock_protect_name(int protect)
    {
        static const char *names[] = {"open", "permopen", "password", "permlock"};
        return (protect >= 0 && protect <= 3) ? names[protect] : "?";
    }

    static bool tag_target_valid(const String &type, const String &value)
    {
        if (type == "epc")
            return value.length() >= 2 && (value.length() % 2) == 0 && value.length() <= 30 && validateHex(value, value.length());
        if (type == "tid")
            return validateHex(value, 24);
        return false;
    }

    // Acrescenta ENum (+ EPC). Para TID acrescenta somente ENum = 0xFF.
    static void append_target_head(ReaderFrame &frame, const String &type, const String &value)
    {
        if (type == "epc")
        {
            const int epc_bytes = value.length() / 2;
            const int epc_words = (epc_bytes + 1) / 2;
            frame.u8((byte)epc_words).hex(value);
            if (epc_bytes % 2)
                frame.u8(0x00); // completa a palavra
        }
        else
        {
            frame.u8(0xFF);
        }
    }

    // Acrescenta a mascara de selecao (apenas para TID). Deve vir depois do password.
    static void append_target_tail(ReaderFrame &frame, const String &type, const String &value)
    {
        if (type == "tid")
            frame.u8(0x02).u16(0x0000).u8(0x60).hex(value);
    }

    // Nome ou numero -> codigo do banco de memoria (0 reserved, 1 epc, 2 tid, 3 user). -1 se invalido.
    static int parse_mem_bank(String text)
    {
        text.trim();
        text.toLowerCase();
        if (text == "reserved" || text == "0")
            return 0;
        if (text == "epc" || text == "1")
            return 1;
        if (text == "tid" || text == "2")
            return 2;
        if (text == "user" || text == "3")
            return 3;
        return -1;
    }

    // Lock: area (kill, access, epc, tid, user ou 0..4). -1 se invalido.
    static int parse_lock_area(String text)
    {
        text.trim();
        text.toLowerCase();
        if (text == "kill" || text == "0")
            return 0;
        if (text == "access" || text == "1")
            return 1;
        if (text == "epc" || text == "2")
            return 2;
        if (text == "tid" || text == "3")
            return 3;
        if (text == "user" || text == "4")
            return 4;
        return -1;
    }

    // Lock: protecao (open, permopen, password, permlock ou 0..3). -1 se invalido.
    static int parse_lock_protect(String text)
    {
        text.trim();
        text.toLowerCase();
        if (text == "open" || text == "0")
            return 0;
        if (text == "permopen" || text == "1")
            return 1;
        if (text == "password" || text == "2")
            return 2;
        if (text == "permlock" || text == "3")
            return 3;
        return -1;
    }

    // Ler words (palavras de 16 bits) de um banco de memoria.
    bool read_data(byte mem, int word_addr, int words, const String &password, const String &type, const String &value)
    {
        String error;
        if (mem > 3)
            error = "invalid memory bank";
        else if (word_addr < 0 || word_addr > 255)
            error = "invalid address (0..255 words)";
        else if (words < 1 || words > 120)
            error = "invalid length (1..120 words)";
        else if (!validateHex(password, 8))
            error = "invalid password (8 hex)";
        else if (!tag_target_valid(type, value))
            error = "invalid target tag";
        if (error.length())
            return op_rejected("READ_DATA", error);

        ReaderFrame frame(0x02);
        append_target_head(frame, type, value);
        frame.u8(mem).u8((byte)word_addr).u8((byte)words).hex(password);
        append_target_tail(frame, type, value);
        frame.op_mem = mem;
        frame.op_addr = (uint16_t)word_addr;
        frame.op_info = "op=read_data;" + info_target(type, value) + info_range(mem, word_addr, words);
        return enqueue_frame(frame);
    }

    // Escrever um bloco de palavras (hex_data com tamanho multiplo de 4 hex = 1 palavra).
    // Nao permite o banco TID (somente leitura).
    bool write_block(byte mem, int word_addr, const String &hex_data, const String &password, const String &type, const String &value)
    {
        String error;
        const int words = hex_data.length() / 4;
        if (mem > 3 || mem == 2)
            error = "invalid memory bank (reserved, epc or user)";
        else if (word_addr < 0 || word_addr > 255)
            error = "invalid address (0..255 words)";
        else if (hex_data.length() == 0 || (hex_data.length() % 4) != 0 || !validateHex(hex_data, hex_data.length()))
            error = "invalid data (hex, multiple of 4 chars)";
        else if (words < 1 || words > 32)
            error = "invalid length (1..32 words)";
        else if (!validateHex(password, 8))
            error = "invalid password (8 hex)";
        else if (!tag_target_valid(type, value))
            error = "invalid target tag";
        if (error.length())
            return op_rejected("TAG_WRITE", error);

        ReaderFrame frame(0x03);
        frame.u8((byte)words);
        append_target_head(frame, type, value);
        frame.u8(mem).u8((byte)word_addr).hex(hex_data).hex(password);
        append_target_tail(frame, type, value);
        frame.op_info = "op=write_block;" + info_target(type, value) + info_range(mem, word_addr, words);
        return enqueue_frame(frame);
    }

    // Monta o frame de lock (0x06). Nao valida: use lock_tag().
    static ReaderFrame build_lock_frame(int area, int protect, const String &password, const String &type, const String &value)
    {
        ReaderFrame frame(0x06);
        append_target_head(frame, type, value);
        frame.u8((byte)area).u8((byte)protect).hex(password);
        append_target_tail(frame, type, value);
        return frame;
    }

    // Lock / unlock de uma area da tag. Protecoes permanentes exigem confirmed = true.
    bool lock_tag(int area, int protect, const String &password, const String &type, const String &value, bool confirmed)
    {
        String error;
        if (area < 0 || area > 4)
            error = "invalid area (kill, access, epc, tid, user)";
        else if (protect < 0 || protect > 3)
            error = "invalid protection (open, permopen, password, permlock)";
        else if (!validateHex(password, 8))
            error = "invalid password (8 hex)";
        else if (!tag_target_valid(type, value))
            error = "invalid target tag";
        else if ((protect == 1 || protect == 3) && !confirmed)
            error = "permanent protection needs ;confirm at the end";
        if (error.length())
            return op_rejected("LOCK", error);

        ReaderFrame frame = build_lock_frame(area, protect, password, type, value);
        frame.op_info = String("op=lock;") + info_target(type, value) + ";area=" + lock_area_name(area) + ";protect=" + lock_protect_name(protect);
        return enqueue_frame(frame);
    }

    // Kill: inutiliza a tag de forma IRREVERSIVEL. Exige confirmed = true.
    bool kill_tag(const String &kill_password, const String &type, const String &value, bool confirmed)
    {
        String error;
        if (!validateHex(kill_password, 8))
            error = "invalid kill password (8 hex)";
        else if (kill_password == "00000000")
            error = "kill password cannot be zero";
        else if (!tag_target_valid(type, value))
            error = "invalid target tag";
        else if (!confirmed)
            error = "kill is irreversible, add ;confirm at the end";
        if (error.length())
            return op_rejected("KILL", error);

        ReaderFrame frame(0x05);
        append_target_head(frame, type, value);
        frame.hex(kill_password);
        append_target_tail(frame, type, value);
        frame.op_info = "op=kill;" + info_target(type, value);
        return enqueue_frame(frame);
    }

    // Apagar palavras de um banco de memoria (reserved, epc ou user).
    bool erase_data(byte mem, int word_addr, int words, const String &password, const String &type, const String &value)
    {
        String error;
        if (mem > 3 || mem == 2)
            error = "invalid memory bank (reserved, epc or user)";
        else if (word_addr < 0 || word_addr > 255)
            error = "invalid address (0..255 words)";
        else if (words < 1 || words > 120)
            error = "invalid length (1..120 words)";
        else if (!validateHex(password, 8))
            error = "invalid password (8 hex)";
        else if (!tag_target_valid(type, value))
            error = "invalid target tag";
        if (error.length())
            return op_rejected("ERASE", error);

        ReaderFrame frame(0x07);
        append_target_head(frame, type, value);
        frame.u8(mem).u8((byte)word_addr).u8((byte)words).hex(password);
        append_target_tail(frame, type, value);
        frame.op_info = "op=erase;" + info_target(type, value) + info_range(mem, word_addr, words);
        return enqueue_frame(frame);
    }

protected:
    bool op_rejected(const char *label, const String &reason)
    {
        myserial.write("#" + String(label) + ":ERROR:" + reason);
        return false;
    }
};
