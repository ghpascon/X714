class periodic_commands_reader : public virtual commands_reader
{
public:
    // Le a temperatura do modulo (resposta: #TEMPERATURA:<valor>).
    void get_temp()
    {
        enqueue_frame(ReaderFrame(0x92), true, true);
    }
};
