#include "ffdemuxer.h"
#include "queue/ffapacketqueue.h"
#include "queue/ffvpacketqueue.h"
#include <iostream>
#include "player/ffplayercontext.h"

#define SEEK_OFFSET 100000LL
// 构造函数
FFDemuxer::FFDemuxer()
    //还没设置过跳转位置 还没发起跳转 还没播放到结尾 还没有播放器上下文
    : playerCtx(nullptr), seekPts(0), seekFlag(false), demuxerEOF(false)
{}
// 析构函数
FFDemuxer::~FFDemuxer() {
    close();
}

// 准备开始解封装
/*
1. 保存 URL
2. 保存音频队列指针（读取的音频包往这里塞）
3. 保存视频队列指针（读取的视频包往这里塞）
4. 保存播放器上下文指针
5. 重置状态（流指针清空、EOF标志复位）
6. 调用 initDemuxer() 真正打开文件
*/
void FFDemuxer::init(const std::string &url_, FFAPacketQueue *aPktQueue_, FFVPacketQueue *vPktQueue_, FFPlayerContext* playerCtx_)
{
    url = url_;
    aPktQueue = aPktQueue_;
    vPktQueue = vPktQueue_;
    playerCtx = playerCtx_;

    // 重置流指针和状态
    aStream = nullptr;
    vStream = nullptr;
    demuxerEOF.store(false, std::memory_order_release);
    seekFlag.store(false, std::memory_order_release);

    initDemuxer();
}


// 每调用一次，从视频文件读取一帧数据
/*
1. 分配一个空盒子（AVPacket）
2. 调用 av_read_frame() 读取一帧压缩数据到盒子里
3. 判断这帧是音频还是视频
4. 扔到对应的队列里
5. 返回
返回 0 → 成功读到一帧
返回 1 → 文件读完了（EOF）
返回 -1 → 出错了
*/
int FFDemuxer::demux()
{
    if (!fmtCtx) {
        std::cerr << "[FFDemuxer] Error: fmtCtx is null, demuxer not initialized!" << std::endl;
        return -1;
    }

    AVPacket* packet = av_packet_alloc();
    av_init_packet(packet);

    int ret = av_read_frame(fmtCtx,packet);

    if(ret < 0){
        if(ret == AVERROR_EOF){
            // 只对存在的流发送null包
            if (aStream) {
                aPktQueue->enqueueNull();
            }
            if (vStream) {
                vPktQueue->enqueueNull();
            }
            std::cout<<"AVERROR_EOF"<<std::endl;
            demuxerEOF.store(true,std::memory_order_release);
            return 1;
        }
        else{
            printError(ret);
            avformat_close_input(&fmtCtx);
            av_packet_free(&packet);
            return -1;
        }
    }

    if(seekFlag.load(std::memory_order_acquire)){
        av_packet_unref(packet);
        av_packet_free(&packet);

        int64_t minPts = seekPts - SEEK_OFFSET * static_cast<int64_t>(AV_TIME_BASE);
        int64_t maxPts = seekPts + SEEK_OFFSET * static_cast<int64_t>(AV_TIME_BASE);
        minPts = FFMIN(FFMAX(minPts, 0), fmtCtx->duration);
        maxPts = FFMIN(maxPts, fmtCtx->duration);

        avformat_seek_file(fmtCtx,-1,minPts,seekPts,maxPts,0);

        // 只对存在的流发送flush包
        if (aStream) {
            aPktQueue->enqueueFlush();
        }
        if (vStream) {
            vPktQueue->enqueueFlush();
        }

        seekFlag.store(false,std::memory_order_release);
        return 0;
    }

    // 只对存在的流进行处理
    if(aStream && packet->stream_index == aStream->index){
        aPktQueue->enqueue(packet);
    }
    else if(vStream && packet->stream_index == vStream->index){
        vPktQueue->enqueue(packet);
    }

    av_packet_free(&packet);

    return 0;
}

//作用：跳到指定时间播放
//举个例子：调用 seek(60) 就是跳到第60秒
/*
1. 如果之前已经播完了，重新打开文件
2. 计算目标时间（秒转成FFmpeg内部单位）
3. 设置 seekFlag = true
4. 返回
注意：它没有真正执行 seek，只是设置了"待执行"的标志
谁来调用它？ 用户拖动进度条时调用
*/
void FFDemuxer::seek(int64_t seekSec) {
    if(demuxerEOF.load(std::memory_order_acquire)){
        close();
        init(url,aPktQueue,vPktQueue, playerCtx);
        demuxerEOF.store(false,std::memory_order_release);
    }
    seekPts = seekSec * AV_TIME_BASE;
    seekFlag.store(true);
}

//作用：返回音频流/视频流的指针
AVStream *FFDemuxer::getAStream()
{
    return aStream;
}

//作用：返回音频流/视频流的指针
AVStream *FFDemuxer::getVStream()
{
    return vStream;
}

//返回视频总共有多少秒
int FFDemuxer::getTotalSec()
{
    if (!fmtCtx || fmtCtx->duration <= 0) {
        if (vStream && vStream->duration > 0 && vStream->duration != AV_NOPTS_VALUE) {
            return static_cast<int>(vStream->duration * av_q2d(vStream->time_base));
        }
        return 0;
    }
    return static_cast<int>(fmtCtx->duration / AV_TIME_BASE);
}

//退出播放时，唤醒所有在队列里等待的线程
void FFDemuxer::wakeAllThread()
{
    vPktQueue->wakeAllThread();
    aPktQueue->wakeAllThread();
}

//关闭文件，释放 FFmpeg 资源
void FFDemuxer::close()
{
    if (fmtCtx) {
        avformat_close_input(&fmtCtx);
    }
}
//把 FFmpeg 的错误码转成人能看懂的文字
void FFDemuxer::printError(int ret)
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

// 打开文件
/*
1. 设置参数：
   - 用多少线程解封装（性能优化）
2. 打开文件
3. 探测流信息（知道有哪些音视频轨道）
4. 遍历所有流，找到音频流和视频流，保存指针
*/
void FFDemuxer::initDemuxer()
{
    // 设置解封装线程数，获取CPU核心数的一半，优化性能
    int cores = av_cpu_count() >> 1;
    av_dict_set(&opts,"threads",std::to_string(cores).c_str(),0);

    std::cerr << "[FFDemuxer] Opening URL: " << url << std::endl;

    int ret = avformat_open_input(&fmtCtx,url.c_str(),nullptr,&opts);
    if(ret < 0){
        avformat_close_input(&fmtCtx);
        printError(ret);
        std::cerr << "[FFDemuxer] Failed to open input!" << std::endl;
        return;
    }

    ret = avformat_find_stream_info(fmtCtx,nullptr);
    if(ret < 0){
        avformat_close_input(&fmtCtx);
        printError(ret);
        return;
    }

    for(size_t i = 0;i< fmtCtx->nb_streams; ++i){
        AVStream* stream = fmtCtx->streams[i];
        AVCodecParameters*codecPar = stream->codecpar;

        if(codecPar->codec_type == AVMEDIA_TYPE_AUDIO){
            aStream = stream;
            aTimeBase = stream->time_base;
            // 设置音频流存在标志
            if (playerCtx) {
                playerCtx->hasAudioStream = true;
            }
        }
        else if(codecPar->codec_type == AVMEDIA_TYPE_VIDEO){
            vStream = stream;
            vTimeBase = stream->time_base;
            // 设置视频流存在标志
            if (playerCtx) {
                playerCtx->hasVideoStream = true;
            }
        }
    }
}
