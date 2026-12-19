#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_read_commands.h"
class reader_read_on_commands : public virtual commands_reader
{
public:
    // Proxima antena ativa (indice 0..ant_qtd-1), em rodizio.
    byte get_current_ant()
    {
        static byte current_ant = 0x00;
        for (int i = 0; i < ant_qtd; i++)
        {
            current_ant = (current_ant + 1) % ant_qtd;
            if (antena[current_ant].active)
            {
                return current_ant;
            }
        }
        current_ant = 0x00;
        return 0x00;
    }

    // Monta o comando de inventario 0x01 com os parametros configurados:
    //   Q/flags | Session | [mascara] | Target | Antena | ScanTime
    ReaderFrame build_inventory_frame(byte ant_index)
    {
        ReaderFrame frame(0x01);

        // bit5 = FastID (EPC + TID na mesma leitura), bits 3..0 = Q inicial
        byte q_byte = q_value & 0x0F;
        if (read_tid)
            q_byte |= 0x20;
        frame.u8(q_byte);
        frame.u8(session);

        // Mascara de selecao (opcional): MaskMem MaskAdr(2) MaskLen(bits) MaskData
        if (inv_mask_mem != 0 && inv_mask_data.length() >= 2 && (inv_mask_data.length() % 2) == 0 && inv_mask_data.length() <= 62)
        {
            frame.u8(inv_mask_mem);
            frame.u16(inv_mask_addr);
            frame.u8((byte)(inv_mask_data.length() * 4));
            frame.hex(inv_mask_data);
        }

        frame.u8(inv_target ? 0x01 : 0x00);
        frame.u8(0x80 + ant_index);
        frame.u8(scan_time);
        return frame;
    }

    void read_on_command()
    {
        const byte ant_index = get_current_ant();
        last_inventory_ant = ant_index + 1;
        send_frame(build_inventory_frame(ant_index), true);
    }
};
