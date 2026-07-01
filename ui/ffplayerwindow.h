#ifndef FFPLAYERWINDOW_H
#define FFPLAYERWINDOW_H

#include <QWidget>
#include <iostream>
#include<QHash>
#include<QStandardItem>
#include<QFileDialog>
#include<QTimer>
#include<opencv2/opencv.hpp>
#include<QDateTime>
#include<QDir>
#include<QListWidget>
#include<QPushButton>
#include<vector>


namespace Ui {
class FFPlayerWindow;
}

extern "C"{
#include"libavformat/avformat.h"
}
class FFGLRenderWidget;
class FFDemuxerThread;
class FFPlayerContext;
class FFARender;
class FFVRender;
class FFEventQueue;
class ConfigurationWidget;

class FFPlayerWindow : public QWidget
{
    Q_OBJECT

public:
    explicit FFPlayerWindow(QWidget *parent = nullptr);
    ~FFPlayerWindow();

    void init(FFPlayerContext* playerCtx_);
    bool openVideoFile(const QString &filePath);

public slots:
    void renderYUV(uint8_t *yBuf, uint8_t *uBuf, uint8_t *vBuf, int width, int height);
    void showPlayerProcessSec(int curSec_);
    void initPlayerTotalSec(int totalSec_,float aspect);
    void onPlayerEnd();
    void setAspect(float aspect);
    void setBlackScreen();
    void setAudioVisualizer(bool enable);
    void initVolumeSlider();
    void resetPlayerState();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event)override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void fullScreen();
    void sendSeekEvent(int value);
    void sendPauseEvent();
    void initPlayer();

    bool addNewVideoToList(const QString &filePath);
    void on_videoListBtn_clicked();
    void on_addVideoBtn_clicked();
    void sendVolumeEvent(int value);
    void adjustVolumeByStep(int delta);

    void onMouseMoved();

    void setFullScreenState(bool flag);
    bool checkOnFrame();
    void on_videoListView_doubleClicked(const QModelIndex &index);

    void onNextBtn_clicked();
    void onPrevBtn_clicked();
    void on_deleteVideoBtn_clicked();
    void saveScreenShot(uint8_t*yBuf,uint8_t*uBuf,uint8_t*vBuf,int width,int height);
    void sendSpeedEvent(int index);

    void onFullScreen(bool checked);
    void screenShot(bool checked);
    void onConfigBtnClicked();
    void onPlaylistCloseClicked();
private:
    void changePauseUI();
    void initStyle();
    void connectSignals();
    void applyWindowModeStyle(bool fullScreenMode);
    void updateHeaderState();
    void updateSpeedChip(int index);
    void updateScreenModeChip(bool fullScreenMode);
    void updateListChip();
    void setVideoListVisible(bool visible);
    void changeUIState(QWidget* widget);
    void setItemFocus(QStandardItem *item,bool status);
    void banSlider();
    void setOnListLabel(const QString &text);
    void adjustVideo(int offset);

    void sendStartEvent(const std::string& url_);
    void sendEndEvent();
    void removeVideoFromList(QStandardItem *item);

    // HUD 管理
    void repositionHud();
    void repositionPlaylist();
    void repositionConfigPopover();

    // 图像滤镜处理
    void applyImageFilters(uint8_t* yBuf, uint8_t* uBuf, uint8_t* vBuf, int width, int height);
    void refreshCurrentFrame();
    bool isPaused() const;

    bool screenShotFlag = false;

private:
    Ui::FFPlayerWindow *ui;
    FFPlayerContext* playerCtx = nullptr;
    FFEventQueue* evQueue;

    // 配置浮窗
    ConfigurationWidget* configWidget = nullptr;

    int totalSec = 0;
    int curSec = 0;

    int totalH = -1;
    int totalM = -1;
    int totalS = -1;

    int readyCount = 0;

    QList<QString> videoList;
    QHash<QStandardItem*,QString>itemHashTable; //存储Item路径
    QStandardItemModel* videoListModel;

    bool sliderStop = false;

    QTimer fullScreenTimer;
    QTimer hudAutoHideTimer;
    bool playerEnd = false;
    std::string url;

    bool playlistVisible = false;
    bool configVisible = false;

    // ===== 图像滤镜/调节状态 =====
    bool filterGray = false;
    bool filterGaussian = false;
    bool filterHorizontalFlip = false;
    bool filterVerticalFlip = false;
    int filterBrightness = 50;   // 0-100, 50=正常
    int filterContrast = 50;     // 0-100, 50=正常
    int filterSaturation = 50;   // 0-100, 50=正常
    std::vector<uint8_t> lastYPlane;
    std::vector<uint8_t> lastUPlane;
    std::vector<uint8_t> lastVPlane;
    int lastFrameWidth = 0;
    int lastFrameHeight = 0;
};

#endif // FFPLAYERWINDOW_H
