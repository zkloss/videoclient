#include"fftimer.h"
#include"queue/ffvframequeue.h"
#include"ui/ffplayerwindow.h"
#include"globalclock.h"
#include<QMetaObject>
#include<QTimer>
#include<iomanip>
#include"event/ffreadyevent.h"
#include"event/ffprocessevent.h"
#include"queue/ffeventqueue.h"
#include"player/ffplayercontext.h"
#include"event/ffendevent.h"

#define NOSYNC_THRESHOLD 10000
const double MIN_INTERVAL_FACTOR = 0.01;
const double MAX_INTERVAL_FACTOR = 2.0;

FFTimer::FFTimer()
    :m_stop(false),seekFlag(false),pauseFlag(false),speedFlag(false),speed(1.0f),speedFactor(1.0f)
{
}

void FFTimer::init(FFPlayerWindow*playerWindow_, FFVDecoder *vDecoder_, FFVFrameQueue *frmQueue_, FFVRender *vRender_, bool hasAudio_)
{
    playerWindow = playerWindow_;
    vDecoder = vDecoder_;
    frmQueue = frmQueue_;
    vRender = vRender_;
    hasAudio = hasAudio_;

    playerCtx = new FFPlayerContext();
    playerCtx->playerWindow = playerWindow_;
    playerCtx->vRender = vRender_;
    playerCtx->vFrmQueue = frmQueue_;

    resetSyncState();
}


void FFTimer::start() {
    m_stop = false;
    resetSyncState();
    if (hasAudio) {
        setTimerInterval(100000LL);
    } else {
        setTimerInterval(33333LL);
    }
    timerTread = std::thread(&FFTimer::work,this);
}

void FFTimer::wait()
{
    if (timerTread.joinable()){
        timerTread.join();
        std::cerr<<"timer thread has joined!"<<std::endl;
    }

}

void FFTimer::stop() {
    m_stop = true;
    pauseFlag = false;
    cond.notify_all();
    pauseCond.notify_all();
}

void FFTimer::seek()
{

    if(!seekFlag.load(std::memory_order_acquire))
    {
        seekFlag.store(true,std::memory_order_release);
    }
}

void FFTimer::pause()
{
    bool flag = pauseFlag.load(std::memory_order_acquire);
    pauseFlag.store(!flag,std::memory_order_release);
    if(flag) {
        pauseCond.notify_one();
    }
}


void FFTimer::close()
{
    seekFlag = false;
    pauseFlag = false;
    speedFlag = false;
    speed = 1.0f;
    speedFactor = 1.0f;
    resetSyncState();
}

void FFTimer::wakeAllThread()
{
    pauseCond.notify_all();
    cond.notify_all();
}

void FFTimer::setSpeed(float speed_)
{
    speedFlag.store(true,std::memory_order_release);
    speed = speed_;
}


void FFTimer::setTimerInterval(std::chrono::milliseconds interval_)
{
    interval = interval_;
}

void FFTimer::setTimerInterval(double interval_)
{
    interval = std::chrono::microseconds(static_cast<int64_t>(interval_));
}

void FFTimer::setTimerInterval(int64_t interval_)
{
    this->interval = std::chrono::microseconds(interval_);
}

void FFTimer::resetSyncState()
{
    lastVideoTime = 0;
    lastSec = -1;
    lastInterval = 0.0;
}

void FFTimer::playVideo()
{
    AVFrame* frame = frmQueue->dequeue();
    if (frame == nullptr){
        stop();
        return;
    }

    if(pauseFlag.load()){
        std::unique_lock<std::mutex>lock(pauseMutex);
        pauseCond.wait(lock);
        pauseFlag.store(false,std::memory_order_release);
    }

    if(!frame->data[0] && !frame->data[1]&&!frame->data[2]){
        av_frame_free(&frame);
        return;
    }

    if(vPars == nullptr){
        initVideo();
    }

    int width = frame->width;
    int height = frame->height;

    int64_t videoTime = 1000 * frame->pts * av_q2d(vPars->timeBase);
    
    if (!hasAudio) {
        if(speedFlag.load(std::memory_order_acquire)){
            speedFactor = speed * 1.25f;
            speedFlag.store(false,std::memory_order_release);
        }
        
        int64_t videoTimeMs = frame->pts * av_q2d(vPars->timeBase) * 1000;
        globalClock::getInstance()->setClock(videoTimeMs);
        sendProcessEvent((videoTimeMs + 500) / 1000);
        
        int64_t interval = standardInterval;
        if (lastVideoTime > 0) {
            int64_t diffMs = videoTimeMs - lastVideoTime;
            interval = static_cast<int64_t>(diffMs * 1000 / speedFactor);
        }
        
        if (interval <= 0 || interval > standardInterval * 10) {
            interval = standardInterval / speedFactor;
        }
        
        setTimerInterval(interval);
        lastVideoTime = videoTimeMs;
        
        copyYUV(frame);

        QMetaObject::invokeMethod(
                    playerWindow, "renderYUV",
                    Qt::QueuedConnection,
                    Q_ARG(uint8_t*,yBuf),
                    Q_ARG(uint8_t*,uBuf),
                    Q_ARG(uint8_t*,vBuf),
                    Q_ARG(int,width),
                    Q_ARG(int,height)
                    );

        av_frame_unref(frame);
        av_frame_free(&frame);
        return;
    }

    int64_t referenceClock = globalClock::getInstance()->getClock();

    // 检查音频时钟是否有效（如果音频时钟未更新，使用视频时间作为参考）
    if (referenceClock == 0 || videoTime > referenceClock + 3000) {
        referenceClock = videoTime;
        globalClock::getInstance()->setClock(videoTime);
    }

    int64_t delay = videoTime - referenceClock;

    if(speedFlag.load(std::memory_order_acquire)){
        speedFactor = speed;
        speedFlag.store(false,std::memory_order_release);
    }
    int ret = optimizeSync(delay,standardInterval* 1.0 / speedFactor);

    if(ret == -1){
        av_frame_unref(frame);
        av_frame_free(&frame);
        return;
    }
    copyYUV(frame);

    QMetaObject::invokeMethod(
                playerWindow, "renderYUV",
                Qt::QueuedConnection,
                Q_ARG(uint8_t*,yBuf),
                Q_ARG(uint8_t*,uBuf),
                Q_ARG(uint8_t*,vBuf),
                Q_ARG(int,width),
                Q_ARG(int,height)
                );

    av_frame_unref(frame);
    av_frame_free(&frame);
}

int FFTimer::optimizeSync(int64_t delay, int64_t adjustedInterval) {
    if (std::abs(delay) > NOSYNC_THRESHOLD) {
        setTimerInterval(adjustedInterval);
        lastInterval = adjustedInterval;
    }
    else {
        double factor = 1.0;
        if (delay > 0) {
            // 视频超前音频，需要放慢
            factor = std::min(1.0 + delay / syncThreshold, MAX_INTERVAL_FACTOR);
        }
        else {
            // 视频落后音频，需要加快（但不要过度跳帧）
            double negativeFactor = std::max(0.5 * speedFactor, 1.0 + delay / syncThreshold);
            factor = std::max(MIN_INTERVAL_FACTOR, negativeFactor);
        }

        if (lastInterval <= 0.0) {
            lastInterval = adjustedInterval;
        }
        double newInterval = adjustedInterval * factor;

        // 平滑过渡
        newInterval = 0.8 * lastInterval + 0.2 * newInterval;

        setTimerInterval(newInterval);
        lastInterval = newInterval;

        // 只有在严重落后时才跳帧，减少卡顿感
        if (delay < -syncThreshold * 4) {
            static size_t dropCount = 0;
            if (dropCount++ % 3 == 0) {  // 减少跳帧频率
                setTimerInterval(1LL);
                return -1;
            }
        }
    }

    return 0;
}

void FFTimer::initVideo()
{
    vPars = new FFVideoPars();
    memcpy(vPars, vDecoder->getVideoPars(), sizeof(FFVideoPars));
    const double fps = av_q2d(vPars->frameRate) > 0.0 ? av_q2d(vPars->frameRate) : 25.0;
    standardInterval = static_cast<int64_t>(1e6 / fps);
    syncThreshold = static_cast<int64_t>(1000 / fps);
    if (standardInterval <= 0) {
        standardInterval = 40000;
    }
    if (syncThreshold <= 0) {
        syncThreshold = 40;
    }
    lastInterval = static_cast<double>(standardInterval);

    //准备事件
    totalSec = vDecoder->getTotalSec();
    FFEvent* event = new FFReadyEvent(playerCtx,totalSec,vPars->width *1.0f / vPars->height);
    FFEventQueue::getInstance().enqueue(event);

}

FFTimer::~FFTimer() {
    stop();
    close();
}

void FFTimer::work()
{
    std::unique_lock<std::mutex>lock(mutex);
    while (!m_stop) {
        cond.wait_for(lock,interval);
        if(!m_stop){
            playVideo();
        }
    }
}

void FFTimer::copyYUV(AVFrame *frame)
{
    yBuf = new uint8_t[frame->width * frame->height];
    uBuf = new uint8_t[frame->width * frame->height /4];
    vBuf = new uint8_t[frame->width * frame->height /4];
    for (int i = 0; i < frame->height; i++) {
        memcpy(yBuf + i * frame->width ,
               frame->data[0] + i * frame->linesize[0],
                frame->width);
    }
    for (int i = 0; i < frame->height / 2; i++) {
        memcpy(uBuf + i * frame->width / 2,
               frame->data[1] + i * frame->linesize[1],
                frame->width / 2);
        memcpy(vBuf + i *  frame->width / 2,
               frame->data[2] + i * frame->linesize[2],
                frame->width / 2);
    }

}

void FFTimer::sendEndEvent()
{
    FFEvent* stopEv = new FFEndEvent(playerCtx);
    FFEventQueue::getInstance().enqueue(stopEv);
}

void FFTimer::sendProcessEvent(int curSeconds)
{
    if (curSeconds == lastSec) {
        return;
    }
    lastSec = curSeconds;
    FFEvent* processEv = new FFProcessEvent(playerCtx, curSeconds);
    FFEventQueue::getInstance().enqueue(processEv);
}
