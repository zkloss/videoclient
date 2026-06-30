#include"ffvdecoder.h"
#include"queue/ffvframequeue.h"
#include"resampler/ffvresampler.h"

FFVDecoder::FFVDecoder()
    :m_stop(false){

}

FFVDecoder::~FFVDecoder()
{
    close();
}

//void FFVDecoder::init(AVStream *stream_,FFVFrameQueue* frmQueue_)
//{
//    stream = stream_;
//    frmQueue = frmQueue_;

//    AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
//    if(codec == nullptr){
//        std::cerr<<"找不到视频解码器"<<std::endl;
//        return;
//    }

//    codecCtx = avcodec_alloc_context3(codec);
//    if(codecCtx== nullptr){
//        std::cerr<<"分配解码器上下文失败"<<std::endl;
//        avcodec_free_context(&codecCtx);
//        return;
//    }

//    int ret = avcodec_parameters_to_context(codecCtx,stream->codecpar);
//    if(ret < 0)
//    {
//        printError(ret);
//        avcodec_free_context(&codecCtx);
//        return;
//    }

//    codecCtx->thread_type = 0x01;
//    codecCtx->thread_count = av_cpu_count() >> 1;

//    ret = avcodec_open2(codecCtx,codec,nullptr);
//    if(ret < 0)
//    {
//        printError(ret);
//        avcodec_free_context(&codecCtx);
//        return;
//    }

//}

void FFVDecoder::init(AVStream *stream_,FFVFrameQueue* frmQueue_)
{
    if (!stream_) {
        return;
    }

    stream = stream_;
    frmQueue = frmQueue_;

    AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if(codec == nullptr){
        std::cerr<<"找不到视频解码器"<<std::endl;
        return;
    }

    codecCtx = avcodec_alloc_context3(codec);
    if(codecCtx== nullptr){
        std::cerr<<"分配解码器上下文失败"<<std::endl;
        avcodec_free_context(&codecCtx);
        return;
    }

    int ret = avcodec_parameters_to_context(codecCtx,stream->codecpar);
    if(ret < 0)
    {
        printError(ret);
        avcodec_free_context(&codecCtx);
        return;
    }

    // 修改线程设置
    codecCtx->thread_type = FF_THREAD_FRAME; // 明确使用帧级多线程
    codecCtx->thread_count = 4; // 限制解码线程数，避免警告

    ret = avcodec_open2(codecCtx,codec,nullptr);
    if(ret < 0)
    {
        printError(ret);
        avcodec_free_context(&codecCtx);
        return;
    }

}

void FFVDecoder::flushDecoder()
{
    avcodec_flush_buffers(codecCtx);
}

int FFVDecoder::getTotalSec()
{
    if (!stream) {
        return 0;
    }

    if (stream->duration > 0 && stream->duration != AV_NOPTS_VALUE) {
        int64_t duration = stream->duration;
        int64_t sec = duration * stream->time_base.num / stream->time_base.den;
        if (sec > 0 && sec < INT_MAX) {
            return static_cast<int>(sec);
        }
    }

    return 0;
}

FFVideoPars* FFVDecoder::getVideoPars()
{
    return swsvPars;
}

void FFVDecoder::enqueueNull()
{
    frmQueue->enqueueNull();
}

void FFVDecoder::wakeAllThread()
{
    frmQueue->wakeAllThread();
}

void FFVDecoder::stop()
{
    m_stop = true;
}

void FFVDecoder::flushQueue()
{
    frmQueue->flushQueue();
}

void FFVDecoder::close()
{
    if(codecCtx){
        avcodec_free_context(&codecCtx);
    }
    if(vPars){
        delete vPars;
        vPars = nullptr;
    }
    if(resampler){
        delete resampler;
        resampler = nullptr;
    }
    if(swsvPars){
        delete swsvPars;
        swsvPars = nullptr;
    }
}

void FFVDecoder::initResampler()
{
    resampler->init(vPars,swsvPars);
}

void FFVDecoder::initVideoPars(AVFrame *frame)
{
    AVRational detectedFrameRate = codecCtx->framerate;
    if (detectedFrameRate.num <= 0 || detectedFrameRate.den <= 0) {
        detectedFrameRate = stream->avg_frame_rate;
    }
    if (detectedFrameRate.num <= 0 || detectedFrameRate.den <= 0) {
        detectedFrameRate = stream->r_frame_rate;
    }
    if (detectedFrameRate.num <= 0 || detectedFrameRate.den <= 0) {
        detectedFrameRate = AVRational{25, 1};
    }

    vPars->timeBase = stream->time_base;
    vPars->pixFmtEnum = codecCtx->pix_fmt;
    vPars->frameRate = detectedFrameRate;
    vPars->width = frame->width;
    vPars->height = frame->height;

    memcpy(swsvPars,vPars,sizeof(FFVideoPars));
    swsvPars->pixFmtEnum = AV_PIX_FMT_YUV420P;
}

void FFVDecoder::decode(AVPacket *packet)
{
    if (!codecCtx) {
        return;
    }

    int ret = avcodec_send_packet(codecCtx,packet);
    if(ret < 0 && ret != AVERROR(EAGAIN)){
        printError(ret);
        return;
    }

    AVFrame* frame = av_frame_alloc();
    while(ret >= 0){
        ret = avcodec_receive_frame(codecCtx,frame);

        if(ret < 0){
            if(ret == AVERROR_EOF){
                break;
            }
            else if(ret == AVERROR(EAGAIN)){
                continue;
            }
            else{
                printError(ret);
                av_frame_free(&frame);
                return;
            }
        }
        else{
            if(vPars == nullptr){
                vPars = new FFVideoPars();
                swsvPars = new FFVideoPars();

                initVideoPars(frame);
                if(vPars->pixFmtEnum != swsvPars->pixFmtEnum){
                    resampler = new FFVResampler();
                    initResampler();
                }
            }

            if(resampler){
                AVFrame* swsFrame = nullptr;
                resampler->resample(frame,&swsFrame);
                av_frame_unref(frame);
                if(m_stop.load(std::memory_order_acquire)){
                    av_frame_unref(swsFrame);
                    av_frame_free(&swsFrame);
                    m_stop.store(false,std::memory_order_release);
                    break;
                }
                else{
                    frmQueue->enqueue(av_frame_clone(swsFrame));
                    av_frame_free(&swsFrame);
                    av_frame_unref(swsFrame);
                }
            }
            else{
                if(m_stop.load(std::memory_order_acquire)){
                    av_frame_unref(frame);
                    m_stop.store(false,std::memory_order_release);
                    break;
                }
                else{
                    frmQueue->enqueue(av_frame_clone(frame));
                    av_frame_unref(frame);
                }
            }
        }
    }
    av_frame_free(&frame);
}

void FFVDecoder::printError(int ret)
{
    char errorBuffer[AV_ERROR_MAX_STRING_SIZE];
    int res = av_strerror(ret,errorBuffer,sizeof errorBuffer);
    if(res < 0){
        std::cerr << "Unknow Error!"<<std::endl;
    }
    else{
        std::cerr<<"Error:"<<errorBuffer<<std::endl;
    }

}
