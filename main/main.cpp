
#include <QApplication>
#include <QMessageBox>
#include <QDebug>
#include <QAudioOutput>
#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMetaType>
#include <QSettings>
#include <QStringList>
#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif
#include"queue/ffvpacketqueue.h"
#include"render/ffarender.h"
#include"render/ffvrender.h"
#include"queue/ffapacketqueue.h"
#include"decoder/ffvdecoder.h"
#include"thread/ffdemuxerthread.h"
#include"demuxer/ffdemuxer.h"
#include"thread/ffadecoderthread.h"
#include"thread/ffvdecoderthread.h"
#include"queue/ffaframequeue.h"
#include"queue/ffvframequeue.h"
#include"player/ffplayercontext.h"
#include"ui/ffplayerwindow.h"
#include"event/ffeventloop.h"
#include"queue/ffeventqueue.h"
#include"thread/ffthreadpool.h"

//注册类型:让Qt能在信号槽里传递 int64_t、uint8_t*、AVFrame* 这些C类型
void registerType(){
    qRegisterMetaType<int64_t>("int64_t");
    qRegisterMetaType<uint8_t*>("uint8_t*");
    qRegisterMetaType<AVFrame*>("AVFrame*");
}

void registerVideoFileAssociations()
{
#ifdef Q_OS_WIN
    const QString appPath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    const QString appName = QFileInfo(appPath).fileName();
    const QString appKey = "HKEY_CURRENT_USER\\Software\\Classes\\Applications\\" + appName;
    const QString command = "\"" + appPath + "\" \"%1\"";
    const QString progId = "VideoClient.Video";
    const QStringList extensions = {".mp4", ".avi", ".mkv", ".mov", ".ts", ".flv", ".wmv", ".m4v"};

    QSettings appSettings(appKey, QSettings::NativeFormat);
    appSettings.setValue(".", "VideoClient");
    appSettings.setValue("FriendlyAppName", "VideoClient");

    QSettings commandSettings(appKey + "\\shell\\open\\command", QSettings::NativeFormat);
    commandSettings.setValue(".", command);

    QSettings supportedTypes(appKey + "\\SupportedTypes", QSettings::NativeFormat);
    for (const QString &ext : extensions) {
        supportedTypes.setValue(ext, "");
    }

    QSettings progIdSettings("HKEY_CURRENT_USER\\Software\\Classes\\" + progId, QSettings::NativeFormat);
    progIdSettings.setValue(".", "VideoClient Video File");

    QSettings progIconSettings("HKEY_CURRENT_USER\\Software\\Classes\\" + progId + "\\DefaultIcon", QSettings::NativeFormat);
    progIconSettings.setValue(".", "\"" + appPath + "\",0");

    QSettings progCommandSettings("HKEY_CURRENT_USER\\Software\\Classes\\" + progId + "\\shell\\open\\command", QSettings::NativeFormat);
    progCommandSettings.setValue(".", command);

    for (const QString &ext : extensions) {
        QSettings extSettings("HKEY_CURRENT_USER\\Software\\Classes\\" + ext + "\\OpenWithProgids", QSettings::NativeFormat);
        extSettings.setValue(progId, "");
    }

#endif
}

static FFARender* aRender= nullptr;
static FFVRender* vRender = nullptr;

static FFADecoder* aDecoder = nullptr;
static FFVDecoder* vDecoder = nullptr;

static FFADecoderThread* aDecoderThread = nullptr;
static FFVDecoderThread* vDecoderThread = nullptr;

static FFAPacketQueue* aPktQueue = nullptr;
static FFVPacketQueue* vPktQueue = nullptr;

static FFAFrameQueue* aFrmQueue = nullptr;
static FFVFrameQueue* vFrmQueue = nullptr;

static FFDemuxerThread* demuxerThread = nullptr;
static FFDemuxer* demuxer = nullptr;

static FFPlayerWindow* playerWindow = nullptr;

static FFPlayerContext* playerCtx = nullptr;

static FFEventLoop* evLoop = nullptr;
static FFThreadPool* threPool = nullptr;

void util(){
    //创建所有组件对象
    // 解复用(分离出音频包和视频包)
    demuxer = new FFDemuxer(); // 解复用器（读取文件）
    demuxerThread = new FFDemuxerThread(); // 解复用线程
    // 包队列（解复用→解码之间的缓冲）
    aPktQueue = new FFAPacketQueue(); // 音频包队列
    vPktQueue = new FFVPacketQueue(); // 视频包队列
    // 解码器(压缩包转成原始数据)
    aDecoder = new FFADecoder(); // 音频解码器
    vDecoder = new FFVDecoder(); // 视频解码器
    // 解码线程(解码需要时间,因此用到线程)
    aDecoderThread = new FFADecoderThread(); // 音频解码线程
    vDecoderThread = new FFVDecoderThread(); // 视频解码线程
    // 帧队列（解码→渲染之间的缓冲）
    aFrmQueue = new FFAFrameQueue(); // 音频帧队列
    vFrmQueue = new FFVFrameQueue(); // 视频帧队列
    // 渲染层(渲染解码后的音频、视频)
    aRender = new FFARender(); // 音频渲染（播放声音）
    vRender = new FFVRender(); // 视频渲染（显示画面）
    //创建上下文和管理器(所有组件需要统一管理)
    playerCtx = new FFPlayerContext(); // 播放器上下文，保存所有组件引用
    // UI
    playerWindow = new FFPlayerWindow(); // 主窗口
    //播放/暂停/跳转需要统一管理
    evLoop = new FFEventLoop(); // 事件循环，处理播放控制事件
    threPool = new FFThreadPool(); //这也是一个线程
    threPool->init(4); // 线程池，4个线程
    //参数1:事件队列，单例模式（全局只有一个） 参数2:线程池，里面有4个线程
    evLoop->init(&FFEventQueue::getInstance(),threPool); // 初始化事件循环

    //把组件组装到上下文
    playerCtx->demuxer = demuxer;
    playerCtx->demuxerThread = demuxerThread;

    playerCtx->aPktQueue = aPktQueue;
    playerCtx->vPktQueue = vPktQueue;

    playerCtx->aDecoderThread = aDecoderThread;
    playerCtx->aDecoder = aDecoder;

    playerCtx->vDecoderThread = vDecoderThread;
    playerCtx->vDecoder = vDecoder;

    playerCtx->aRender = aRender;
    playerCtx->vRender = vRender;

    playerCtx->aFrmQueue = aFrmQueue;
    playerCtx->vFrmQueue = vFrmQueue;

    //把窗口指针存到"总管家"里，方便其他模块需要时获取
    playerCtx->playerWindow = playerWindow;

    //窗口开始初始化，绑定所有组件（渲染器、解码器等）
    playerWindow->init(playerCtx);

    //启动事件循环线程，开始监听播放/暂停/跳转等命令
    evLoop->start();

    //注册Qt元类型，让信号槽能传递 int64_t、uint8_t*、AVFrame* 这些C类型
    registerType();
}

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    QIcon icon(":/picture/logo.png");
    a.setWindowIcon(icon);
    registerVideoFileAssociations();
    util();
    playerWindow->show();
    const QStringList arguments = QCoreApplication::arguments();
    if (arguments.size() > 1) {
        const QString filePath = QFileInfo(arguments.at(1)).absoluteFilePath();
        playerWindow->openVideoFile(filePath);
    }
    return a.exec();
}
