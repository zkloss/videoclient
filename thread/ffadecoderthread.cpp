#include "ffadecoderthread.h"
#include"queue/ffapacketqueue.h"
#include"decoder/ffadecoder.h"
#include"queue/ffpacket.h"
#include"player/ffplayercontext.h"
#include"event/ffendevent.h"
#include"queue/ffeventqueue.h"
FFADecoderThread::FFADecoderThread()
{

}

FFADecoderThread::~FFADecoderThread()
{
    if(aPktQueue){
        delete aPktQueue;
        aPktQueue = nullptr;
    }
    if(aDecoder) {
        delete aDecoder;
        aDecoder = nullptr;
    }
    if(playerCtx){
        delete playerCtx;
        playerCtx = nullptr;
    }

}

void FFADecoderThread::init(FFADecoder *aDecoder_, FFAPacketQueue* aPktQueue_)
{
    aDecoder = aDecoder_;
    aPktQueue = aPktQueue_;

    playerCtx = new FFPlayerContext();
    playerCtx->aDecoderThread = this;
    playerCtx->aPktQueue = aPktQueue_;

}

void FFADecoderThread::wakeAllThread()
{
    if(aPktQueue){
        aPktQueue->wakeAllThread();
    }
    if(aDecoder){
        aDecoder->wakeAllThread();
    }
}

void FFADecoderThread::close()
{
    if(aDecoder){
        aDecoder->close();
    }
}

void FFADecoderThread::run()
{
    while(!m_stop){
        FFPacket* pkt = aPktQueue->dequeue();
        if(pkt == nullptr){
            if (m_stop) {
                break;
            }
            continue;
        }
        if(pkt->serial != aPktQueue->getSerial()){ //seek操作
            aPktQueue->flushQueue();
            aDecoder->flushQueue();

            aDecoder->flushDecoder();

            std::cerr<<"flush aDecoder"<<std::endl;
        }
        else{
            if(pkt->type == NULLP && pkt->packet.data == nullptr){ //读取完毕，冲刷解码器
                aDecoder->decode(nullptr);
                std::cerr<< "null apacket !"<< std::endl;
                aDecoder->enqueueNull();
                // 注意：不要在这里设置 m_stop = true，否则会导致线程提前退出
            }
            else{ //正常读取
                aDecoder->decode(&pkt->packet);
            }
            av_packet_unref(&pkt->packet);
            av_freep(&pkt);
        }
    }
}

void FFADecoderThread::sendEndEvent()
{
    FFEvent* stopEv =new FFEndEvent(playerCtx);
    FFEventQueue::getInstance().enqueue(stopEv);
}


