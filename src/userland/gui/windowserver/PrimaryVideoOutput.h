#ifndef PRIMARYVIDEOOUTPUT_H
#define PRIMARYVIDEOOUTPUT_H
#include <Services/interface/IVideoOutput.h>

//Backend concreto: video primary de mkfree (CVideoManager rutea al graphic
//actual — bxvga si esta presente, si no vga). Encapsula el open + ioctl.
class PrimaryVideoOutput : public IVideoOutput {
public:
    PrimaryVideoOutput();
    ~PrimaryVideoOutput();
    bool setMode(int width, int height, int bpp)             override;
    void present(int* buffer, Grect area, int srcStride)     override;
private:
    int _fd;
};

#endif
