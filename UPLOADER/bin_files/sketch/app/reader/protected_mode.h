#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/protected_mode.h"
class protected_mode : public virtual commands_reader
{
public:
    // Ativa/desativa o modo protegido (cmd 0xE9) de uma tag identificada pelo EPC.
    bool protected_mode_tag(String epc, String password, bool enable)
    {
        // EPC aceito: 1..12 bytes (2..24 hex), tamanho par
        if (epc.length() == 0 || epc.length() % 2 != 0 || epc.length() > 24 || password.length() != 8)
            return false;
        if (!validateHex(epc, epc.length()) || !validateHex(password, 8))
            return false;

        const int epc_len = epc.length() / 2;
        const int epc_words = (epc_len + 1) / 2;

        ReaderFrame frame(0xE9);
        frame.u8((byte)epc_words).hex(epc);
        if (epc_len % 2)
            frame.u8(0x00); // padding para completar a palavra
        frame.u8(enable ? 0x01 : 0x00).hex(password);
        String epc_upper = epc;
        epc_upper.toUpperCase();
        frame.op_info = "op=protected_mode;target=epc;epc=" + epc_upper + ";enable=" + String(enable ? "on" : "off");
        return enqueue_frame(frame);
    }

    // Ativa/desativa o inventario protegido no leitor (cmd 0xEA / 0x0E).
    void protected_inventory(bool enable, String password = "00000000")
    {
        reader_in_protected_inventory = enable;
        enqueue_frame(reader_frame_protected_inventory(enable, password));
    }
};
