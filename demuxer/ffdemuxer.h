 #ifndef FFDEMUXER_H
#define FFDEMUXER_H

#include<string>
#include<iostream>
#include<atomic> // 引入std::atomic，用于多线程安全的布尔变量
extern "C" {
#include <libavformat/avformat.h> //avformat.h 包含 AVFormatContext、AVPacket、AVStream 等核心结构体
#include<libavutil/cpu.h> //cpu.h 包含 av_cpu_count() 获取CPU核心数
}

class FFVPacketQueue;
class FFAPacketQueue;
class FFPlayerContext;

class FFDemuxer {
public:
    explicit FFDemuxer(); // 构造函数，explicit防止隐式转换
    FFDemuxer(const FFDemuxer&) = delete; // 删除拷贝构造函数，禁止复制对象
    FFDemuxer& operator=(const FFDemuxer&) = delete; // 删除赋值运算符，同上
    ~FFDemuxer(); // 析构函数，对象销毁时自动调用，用于清理资源

    //初始化函数，传入视频URL和音视频队列
    void init(std::string const& url, FFAPacketQueue* aPktQueue_, FFVPacketQueue* vPktQueue_, FFPlayerContext* playerCtx_ = nullptr);
    int demux(); // 解封装函数，每调用一次读取一帧数据，返回0成功
    void seek(int64_t seekSec); // 跳转函数，传入要跳到的秒数
    AVStream* getAStream(); // 获取音频流指针
    AVStream* getVStream(); // 获取视频流指针
    int getTotalSec(); // 获取视频总时长（秒）
    void wakeAllThread(); // 唤醒所有等待队列的线程
    void close(); // 关闭解封装器，释放资源
    // 内联函数：检查是否初始化成功
    bool isInitialized() const { return fmtCtx != nullptr; }

private:
    void printError(int ret); //把FFmpeg的错误码转成可读的错误信息
    void initDemuxer(); //初始化解封装器的具体实现
private:
    std::string url;// 存储视频文件路径或URL

    AVFormatContext* fmtCtx = nullptr; // FFmpeg解封装的核心结构体指针
    // fmtCtx 是FFmpeg的"总管家"，打开文件后所有信息都在这里面
    // 包含：音视频流信息、时长、码率、metadata等
    AVDictionary* opts = nullptr; // 存储键值对的字典，用于传递配置选项
    AVStream* aStream = nullptr; // 音频流指针，指向fmtCtx中的某个stream
    AVStream* vStream = nullptr; // 视频流指针，指向fmtCtx中的某个stream

    FFAPacketQueue* aPktQueue = nullptr; // 音频包队列指针，待读取的音频包扔这里
    FFVPacketQueue* vPktQueue = nullptr; // 视频包队列指针，待读取的视频包扔这里
    FFPlayerContext* playerCtx = nullptr; // 播放器上下文指针，用于同步和状态管理

    // 音频时间基，定义音频时间戳的单位精度
    // 比如aTimeBase = {1, 44100}表示以1/44100秒为单位
    AVRational aTimeBase;
    // 视频时间基，同上
    // 比如vTimeBase = {1, 25}表示以1/25秒为单位
    AVRational vTimeBase;

    // seek目标时间，单位是FFmpeg的时间单位
    // FFmpeg内部用pts * time_base 来表示时
    int64_t seekPts;
    // 原子布尔量，标记是否需要执行seek操作
    // atomic保证多线程同时读写不会出问题
    std::atomic<bool>seekFlag;
    // 原子布尔量，标记是否已经播放到文件末尾
    std::atomic<bool> demuxerEOF;

};

#endif // FF_DEMUXER_H
