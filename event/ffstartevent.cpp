#include "ffstartevent.h"
#include "clock/globalclock.h"

FFStartEvent::FFStartEvent(FFPlayerContext* playerCtx, const std::string& url_)
    : FFEvent(playerCtx), url(url_)
{
    demuxerThread = playerCtx->demuxerThread;
    vDecoderThread = playerCtx->vDecoderThread;
    aDecoderThread = playerCtx->aDecoderThread;
    aRender = playerCtx->aRender;
    vRender = playerCtx->vRender;
    demuxer = playerCtx->demuxer;
    aDecoder = playerCtx->aDecoder;
    vDecoder = playerCtx->vDecoder;
    aPktQueue = playerCtx->aPktQueue;
    vPktQueue = playerCtx->vPktQueue;
    aFrmQueue = playerCtx->aFrmQueue;
    vFrmQueue = playerCtx->vFrmQueue;
    playerWindow = playerCtx->playerWindow;
}

void FFStartEvent::work()
{
    stopAll();
    initAll();
    startAll();
}

void FFStartEvent::stopAll()
{
    demuxerThread->stop();
    demuxerThread->wakeAllThread();
    demuxerThread->wait();
    demuxerThread->close();

    std::cerr<<"demuxerThread stop!"<<std::endl;

    if (playerCtx->hasAudioStream) {
        if (aRender) {
            aRender->wakeAllThread();
        }
        if (aDecoderThread) {
            aDecoderThread->stop();
            aDecoderThread->wait();
            aDecoderThread->close();
            std::cerr<<"aDecoderThread stop!"<<std::endl;
        }
        if (aPktQueue) {
            aPktQueue->close();
        }
        if (aFrmQueue) {
            aFrmQueue->close();
            std::cerr<<"aPktQueue stop!"<<std::endl;
        }
        if (aRender) {
            aRender->stop();
            aRender->wait();
            aRender->close();
            std::cerr<<"aRender stop!"<<std::endl;
        }
    }

    if (playerCtx->hasVideoStream) {
        if (vRender) {
            vRender->wakeAllThread();
        }
        if (vDecoderThread) {
            vDecoderThread->stop();
            vDecoderThread->wait();
            vDecoderThread->close();
            std::cerr<<"vDecoderThread stop!"<<std::endl;
        }
        if (vPktQueue) {
            vPktQueue->close();
        }
        if (vFrmQueue) {
            vFrmQueue->close();
            std::cerr<<"vPktQueue stop!"<<std::endl;
        }
        if (vRender) {
            vRender->stop();
            vRender->wait();
            vRender->close();
            std::cerr<<"vRender stop!"<<std::endl;
        }
    }
}

void FFStartEvent::initAll()
{
    demuxer->init(url, aPktQueue, vPktQueue);
    demuxerThread->init(demuxer);

    if (!demuxer->isInitialized()) {
        std::cerr << "[FFStartEvent] Demuxer initialization failed!" << std::endl;
        return;
    }

    playerWindow->resetPlayerState();
    globalClock::getInstance()->initClock();

    AVStream* aStream = demuxer->getAStream();
    playerCtx->hasAudioStream = (aStream != nullptr);
    if (playerCtx->hasAudioStream) {
        aDecoder->init(aStream, aFrmQueue);
        aDecoderThread->init(aDecoder, aPktQueue);
        aRender->init(aFrmQueue, aDecoder, playerWindow);
    }

    AVStream* vStream = demuxer->getVStream();
    playerCtx->hasVideoStream = (vStream != nullptr);
    if (playerCtx->hasVideoStream) {
        vDecoder->init(vStream, vFrmQueue);
        vDecoderThread->init(vDecoder, vPktQueue);
        vRender->init(vDecoder, vFrmQueue, playerWindow, playerCtx->hasAudioStream);
    }
}

void FFStartEvent::startAll()
{
    aPktQueue->start();
    vPktQueue->start();

    aFrmQueue->start();
    vFrmQueue->start();

    demuxerThread->start();

    if (playerCtx->hasVideoStream) {
        vDecoderThread->start();
        vRender->start();
        vRender->wakeAllThread();
    } else if (playerCtx->hasAudioStream) {
        playerWindow->setAudioVisualizer(true);
    }

    if (playerCtx->hasAudioStream) {
        aDecoderThread->start();
        aRender->start();
        aRender->wakeAllThread();
    }
}
