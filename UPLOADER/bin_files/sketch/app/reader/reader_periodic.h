#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_periodic.h"
class periodic_commands_reader : public virtual commands_reader
{
public:
    // Le a temperatura do modulo (resposta: #TEMPERATURA:<valor>).
    void get_temp()
    {
        enqueue_frame(ReaderFrame(0x92), true, true);
    }
};
