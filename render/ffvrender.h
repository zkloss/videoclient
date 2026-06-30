#ifndef FFVRENDER_H
#define FFVRENDER_H

#include"decoder/ffvdecoder.h"
#include<chrono>
#include<atomic>
extern "C"{
#include"libavformat/avformat.h"
}

class FFTimer;
class FFVFrameQueue;
class FFPlayerWindow;
class FFPlayerContext;


class FFVRender
{
public:
    FFVRender();
    ~FFVRender();

    void init(FFVDecoder* vDecoder_, FFVFrameQueue* frmQueue_,FFPlayerWindow* playerWindow_, bool hasAudio_ = true);
    void start();
    void stop();
    void seek();
    void pause();
    void wait();
    void close();
    void setSpeed(float speed);

    void wakeAllThread();
private:
    void initTimer(bool hasAudio_);

private:
    FFVDecoder* vDecoder = nullptr;
    FFVFrameQueue* frmQueue = nullptr;
    FFPlayerWindow* playerWindow = nullptr;

    FFTimer* timer = nullptr;

};

#endif // FFVRENDER_H
