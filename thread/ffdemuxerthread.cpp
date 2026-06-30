#include "ffdemuxerthread.h"
#include "demuxer/ffdemuxer.h"
#include "queue/ffvpacketqueue.h"
#include "queue/ffapacketqueue.h"
#include "queue/ffeventqueue.h"
#include "player/ffplayercontext.h"
#include "event/ffendevent.h"
#include <thread>
#include <chrono>
FFDemuxerThread::FFDemuxerThread()

{

}

FFDemuxerThread::~FFDemuxerThread()
{
    if(demuxer){
        delete demuxer;
        demuxer = nullptr;
    }
    if(playerCtx){
        delete playerCtx;
        playerCtx = nullptr;
    }
}


void FFDemuxerThread::init(FFDemuxer* demuxer_)
{
    demuxer = demuxer_;

    playerCtx = new FFPlayerContext();
    playerCtx->demuxerThread = this;
}

void FFDemuxerThread::wakeAllThread()
{
    if(demuxer){
        demuxer->wakeAllThread();
    }
    cond.notify_all();
}

void FFDemuxerThread::seek(int64_t seekSec)
{
    if(demuxer){
        demuxer->seek(seekSec);
    }
    cond.notify_all();
}

void FFDemuxerThread::close()
{
    if(demuxer){
        demuxer->close();
    }
    cond.notify_all();
}

void FFDemuxerThread::run()
{
    while(!m_stop){
        if(!demuxer || !demuxer->isInitialized()){
            std::cerr << "[FFDemuxerThread] Demuxer not initialized, waiting..." << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        int ret = demuxer->demux();
        if(ret == 1){ //EOF
            std::unique_lock<std::mutex>lock(mutex);
            std::cerr<<"EOF waiting..."<<std::endl;
            cond.wait(lock);
        }
        if(ret < 0){
            std::cerr << "[FFDemuxerThread] Demux error, stopping..." << std::endl;
            break;
        }
        if(m_stop){
            break;
        }
    }

}

void FFDemuxerThread::sendStopEvent()
{
    FFEvent* stopEv = new FFEndEvent(playerCtx);
    FFEventQueue::getInstance().enqueue(stopEv);
}
