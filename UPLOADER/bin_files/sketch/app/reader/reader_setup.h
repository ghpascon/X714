#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_setup.h"
// ============================================================================
// Comandos de configuracao (setup) do leitor.
// Cada comando e montado com ReaderFrame (Len e CRC calculados automaticamente).
// ============================================================================

// Comando 0xEA (subcomando 0x0E): modo de inventario protegido.
static ReaderFrame reader_frame_protected_inventory(bool enable, String password)
{
    if (!validateHex(password, 8))
        password = "00000000";

    byte pwd[4];
    for (int i = 0; i < 4; i++)
        pwd[i] = (byte)strtoul(password.substring(i * 2, i * 2 + 2).c_str(), NULL, 16);

    const byte enable_byte = enable ? 0x01 : 0x00;
    const byte target = enable_byte ^ pwd[0] ^ pwd[1] ^ pwd[2] ^ pwd[3];

    ReaderFrame frame(0xEA);
    frame.u8(0x00).u8(0x0E).u8(enable_byte).bytes(pwd, 4).u8(target);
    return frame;
}

class setup_commands_reader : public virtual commands_reader
{
public:
    // Mascara de antenas ativas (bit0 = antena 1 ... bit3 = antena 4).
    byte get_active_ant()
    {
        byte ants = 0;
        for (int i = 0; i < ant_qtd; i++)
        {
            if (antena[i].active)
                ants |= (byte)(1 << i);
        }
        return ants;
    }

    // Monta o comando do passo `s` da sequencia de setup.
    // Retorna false quando nao ha mais passos (setup concluido).
    bool setup_build_step(byte s, ReaderFrame &frame)
    {
        frame = ReaderFrame(0x00);
        switch (s)
        {
        case 0: // informacoes do leitor
            frame = ReaderFrame(0x21);
            break;
        case 1: // endereco do leitor
            frame = ReaderFrame(0x24);
            frame.u8(0x00);
            break;
        case 2: // banda de frequencia
            frame = ReaderFrame(0x22);
            frame.u8(0xF4).u8(0x1A);
            break;
        case 3: // modo de trabalho (resposta)
            frame = ReaderFrame(0x76);
            frame.u8(0x00);
            break;
        case 4: // sessao Gen2
            frame = ReaderFrame(0x75);
            frame.u8(0x00).u8(0x00).u8(0x01).u8(0x44).u8(session).u8(0x01).u8(0x00).u8(0x00).u8(0x00);
            myserial.write("#SESSION:" + String(session, DEC));
            break;
        case 5: // tag focus
            frame = ReaderFrame(0xEA);
            frame.u8(0x00).u8(0x08).u8(0x00);
            break;
        case 6: // inventario protegido
            frame = reader_frame_protected_inventory(protected_inventory_enabled, protected_inventory_password);
            reader_in_protected_inventory = protected_inventory_enabled;
            break;
        case 7: // verificacao de antena
            frame = ReaderFrame(0x66);
            frame.u8(ant_check ? 0x01 : 0x00);
            break;
        case 8: // relogio do leitor
            frame = ReaderFrame(0x25);
            frame.u8(0x00);
            break;
        case 9: // pulso de antena
            frame = ReaderFrame(0x48);
            frame.u8(0x0F);
            break;
        case 10: // tentativas de escrita
            frame = ReaderFrame(0x7B);
            frame.u8(0x80 + (write_retry & 0x07));
            break;
        case 11: // parametros de consulta (query)
            frame = ReaderFrame(0xEA);
            frame.u8(0x00).u8(0x07).u8(0x00).u8(0x02).u8(0x00);
            break;
        case 12: // potencia de escrita
            frame = ReaderFrame(0x79);
            frame.u8(0x80 + get_write_power());
            break;
        case 13: // RF mode (profile), formato 2: opt=2 (nao grava na flash do leitor)
            frame = build_rf_mode_set(rf_mode);
            break;
        case 14: // antenas ativas
            frame = ReaderFrame(0x3F);
            frame.u8(get_active_ant());
            break;
        case 15: // potencia das antenas
            frame = ReaderFrame(0x2F);
            if (one_ant)
                frame.u8(antena[0].power);
            else
                frame.u8(antena[0].power).u8(antena[1].power).u8(antena[2].power).u8(antena[3].power);
            break;
        default:
            return false;
        }
        return true;
    }

    // Potencia de escrita efetiva: configurada ou automatica.
    // Na automatica usa a potencia da antena 1, com minimo de 27 dBm (limitacao do leitor).
    byte get_write_power()
    {
        if (write_power > 0)
            return write_power;
        return (byte)max(27, (int)antena[0].power);
    }

    // Comando 0x7F formato 2. opt: 0 = ler, 1 = gravar na flash, 2 = aplicar sem gravar.
    ReaderFrame build_rf_mode_set(uint16_t mode, byte opt = 0x02)
    {
        ReaderFrame frame(0x7F);
        frame.u8(opt).u16(mode);
        return frame;
    }

    // Alterna a banda de frequencia durante a leitura (fire-and-forget, sem travar o link).
    void band_hop_if_due()
    {
        static bool alt_band = false;
        static unsigned long last_hop_ms = 0;
        const unsigned long interval = 500;

        if (millis() - last_hop_ms < interval)
            return;
        last_hop_ms = millis();
        alt_band = !alt_band;

        ReaderFrame frame(0x22);
        if (alt_band)
            frame.u8(0xCB).u8(0x00);
        else
            frame.u8(0xF4).u8(0x1A);
        send_frame(frame, false);
    }

    // Limpa o buffer interno de tags do leitor (sem resposta esperada).
    void clear_buffer()
    {
        send_frame(ReaderFrame(0x73), false);
    }

    // Mede o return loss da antena `ant` (1..ant_qtd). freq em kHz (valores < 1000 sao tratados como MHz).
    void measure_rl(int ant, long freq = 915000)
    {
        if (freq < 1000)
            freq *= 1000; // MHz -> kHz
        if (ant < 1 || ant > ant_qtd)
            return;

        ReaderFrame frame(0x91);
        frame.u8((byte)((freq >> 24) & 0xFF)).u8((byte)((freq >> 16) & 0xFF)).u8((byte)((freq >> 8) & 0xFF)).u8((byte)(freq & 0xFF));
        frame.u8((byte)(ant - 1));
        frame.op_addr = (uint16_t)ant;
        enqueue_frame(frame);
    }

    // Le o RF mode atualmente ativo no leitor (resposta: #RF_MODE_READER:<n>).
    void request_rf_mode()
    {
        enqueue_frame(build_rf_mode_set(0, 0x00));
    }

    void request_reader_info()
    {
        enqueue_frame(ReaderFrame(0x21), true, true);
    }
};
