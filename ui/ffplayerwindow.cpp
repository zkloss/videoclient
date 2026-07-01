#include "ffplayerwindow.h"
#include "ui_ffplayerwindow.h"

#include "clientstylesheet.h"
#include "configurationwidget.h"
#include <vector>
#include <algorithm>
#include "event/ffendevent.h"
#include "event/ffpauseevent.h"
#include "event/ffseekevent.h"
#include "event/ffspeedevent.h"
#include "event/ffstartevent.h"
#include "event/ffvolumeevent.h"
#include "player/ffplayercontext.h"
#include "queue/ffeventqueue.h"
#include "render/ffarender.h"
#include "render/ffvrender.h"
#include "thread/ffdemuxerthread.h"
#include <cmath>

FFPlayerWindow::FFPlayerWindow(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FFPlayerWindow)
    , videoListModel(new QStandardItemModel(this))
{
    ui->setupUi(this);

    // ===== 创建配置浮窗 =====
    configWidget = new ConfigurationWidget(ui->videoContainer);
    configWidget->setObjectName("configWidget");
    configWidget->hide();

    // ===== 将 HUD 和 playlist 从 layout 移除，以便手动管理叠层 =====
    ui->videoContainerLayout->removeWidget(ui->hudOverlay);
    ui->videoContainerLayout->removeWidget(ui->playlistPanel);
    ui->hudOverlay->setVisible(true);
    ui->playlistPanel->setVisible(false);

    ui->videoListView->setModel(videoListModel);

    // 关闭按钮
    connect(ui->playlistCloseBtn, &QPushButton::clicked, this, &FFPlayerWindow::onPlaylistCloseClicked);

    initPlayer();
}

FFPlayerWindow::~FFPlayerWindow()
{
    if (playerCtx) {
        delete playerCtx;
        playerCtx = nullptr;
    }
    delete ui;
}

void FFPlayerWindow::init(FFPlayerContext *playerCtx_)
{
    playerCtx = playerCtx_;
    evQueue = &FFEventQueue::getInstance();
}

void FFPlayerWindow::resetPlayerState()
{
    playerEnd = false;
    sliderStop = false;
    curSec = 0;
    readyCount = 0;
    ui->processSlider->setValue(0);
    initVolumeSlider();
    updateHeaderState();
}

void FFPlayerWindow::initStyle()
{
    // ===== 全局窗口 + 菜单栏 =====
    setObjectName("FFPlayerWindow");
    setStyleSheet(
        "QWidget#FFPlayerWindow {"
        "background: #e8e8e8;"
        "}"
    );

    // 菜单栏
    ui->menuBar->setStyleSheet(
        "QFrame#menuBar {"
        "background: rgba(255,255,255,0.72);"
        "border-bottom: 1px solid rgba(0,0,0,0.05);"
        "}"
    );
    ui->trafficRed->setStyleSheet(menuBarStyle::trafficRed);
    ui->trafficYellow->setStyleSheet(menuBarStyle::trafficYellow);
    ui->trafficGreen->setStyleSheet(menuBarStyle::trafficGreen);
    ui->menuTitle->setStyleSheet(
        "QLabel {"
        "font: 600 25px 'Microsoft YaHei', -apple-system, sans-serif;"
        "color: #1d1d1f;"
        "background: transparent;"
        "border: none;"
        "}"
    );
    ui->menuStatus->setStyleSheet(
        "QLabel {"
        "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
        "color: #86868b;"
        "background: transparent;"
        "border: none;"
        "}"
    );

    // ===== 视频容器 / 画面 =====
    ui->videoContainer->setStyleSheet(
        "QFrame#videoContainer {"
        "background: #000000;"
        "border: none;"
        "}"
    );
    ui->screenFrame->setStyleSheet(
        "QFrame#screenFrame {"
        "background: #000000;"
        "border: none;"
        "}"
    );

    // ===== HUD 叠加层 =====
    ui->hudOverlay->setStyleSheet(hudStyle::overlayFrame);
    ui->processSlider->setStyleSheet(hudStyle::progressSlider);
    ui->timeLabel->setStyleSheet(hudStyle::timeLabel);

    // ===== 播放列表面板（浮动） =====
    ui->playlistPanel->setStyleSheet(playlistStyle::panel);
    ui->playlistTitle->setStyleSheet(playlistStyle::header);
    ui->playlistCloseBtn->setStyleSheet(
        "QPushButton {"
        "font-size: 26px; color: #86868b; background: transparent; border: none;"
        "}"
        "QPushButton:hover { color: #1d1d1f; }"
    );
    ui->onListTabel->setStyleSheet(playlistStyle::nowPlaying);
    ui->videoListView->setStyleSheet(playlistStyle::listView);
    ui->addVideoBtn->setStyleSheet(playlistStyle::addBtn);
    ui->deleteVideoBtn->setStyleSheet(playlistStyle::delBtn);

    // ===== 初始状态 =====
    updateSpeedChip(0);
    updateScreenModeChip(false);
    updateListChip();
    updateHeaderState();

    // 第一次定位
    repositionHud();
}

void FFPlayerWindow::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    repositionHud();
    repositionPlaylist();
    repositionConfigPopover();
}

// ==================== HUD / 面板定位 ====================

void FFPlayerWindow::repositionHud()
{
    if (!ui->hudOverlay) return;
    const int hudHeight = 82;
    const int hudMargin = 12;
    const int containerW = ui->videoContainer->width();
    const int containerH = ui->videoContainer->height();

    ui->hudOverlay->setGeometry(
        hudMargin,
        containerH - hudHeight - hudMargin,
        containerW - hudMargin * 2,
        hudHeight
    );
    // 用圆角遮住 HUD 底部 — 保持与视频容器一致
    ui->hudOverlay->raise();
}

void FFPlayerWindow::repositionPlaylist()
{
    if (!ui->playlistPanel) return;
    if (playlistVisible) {
        const int pw = 300;
        const int margin = 0;
        // 固定在右侧
        ui->playlistPanel->setGeometry(
            ui->videoContainer->width() - pw - margin, 0,
            pw, ui->videoContainer->height()
        );
        ui->playlistPanel->raise();
        ui->playlistPanel->setVisible(true);
    } else {
        ui->playlistPanel->setVisible(false);
    }
}

void FFPlayerWindow::repositionConfigPopover()
{
    if (!configWidget) return;
    if (configVisible) {
        const int cw = 420;
        const int ch = 380;
        // 固定在左侧
        const int x = 16;
        const int hudH = 82;
        int y = ui->videoContainer->height() - hudH - 16 - ch;
        configWidget->setGeometry(x, qMax(10, y), cw, ch);
        configWidget->raise();
        configWidget->setVisible(true);
    } else {
        configWidget->setVisible(false);
    }
}

// ==================== 图像滤镜/调节处理 ====================

void FFPlayerWindow::applyImageFilters(uint8_t* yBuf, uint8_t* uBuf, uint8_t* vBuf, int width, int height)
{
    bool needProcess = filterGray || filterGaussian ||
                       filterHorizontalFlip || filterVerticalFlip ||
                       filterBrightness != 50 || filterContrast != 50 || filterSaturation != 50;
    if (!needProcess) return;

    int uvW = width / 2;
    int uvH = height / 2;
    int ySize = width * height;
    int uvSize = uvW * uvH;

    if (filterBrightness != 50) {
        int delta = (filterBrightness - 50) * 2;
        for (int i = 0; i < ySize; ++i) {
            int v = yBuf[i] + delta;
            yBuf[i] = static_cast<uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
        }
    }

    if (filterContrast != 50) {
        float factor = filterContrast / 50.0f;
        for (int i = 0; i < ySize; ++i) {
            int v = static_cast<int>((yBuf[i] - 128) * factor + 128);
            yBuf[i] = static_cast<uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
        }
    }

    if (filterSaturation != 50) {
        float factor = filterSaturation / 50.0f;
        for (int i = 0; i < uvSize; ++i) {
            int u = static_cast<int>((uBuf[i] - 128) * factor + 128);
            int v = static_cast<int>((vBuf[i] - 128) * factor + 128);
            uBuf[i] = static_cast<uint8_t>(u < 0 ? 0 : (u > 255 ? 255 : u));
            vBuf[i] = static_cast<uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
        }
    }

    if (filterGray) {
        memset(uBuf, 128, uvSize);
        memset(vBuf, 128, uvSize);
    }

    if (filterHorizontalFlip) {
        for (int row = 0; row < height; ++row) {
            uint8_t* rowStart = yBuf + row * width;
            for (int col = 0; col < width / 2; ++col) {
                std::swap(rowStart[col], rowStart[width - 1 - col]);
            }
        }
        for (int row = 0; row < uvH; ++row) {
            uint8_t* rowStart = uBuf + row * uvW;
            for (int col = 0; col < uvW / 2; ++col) {
                std::swap(rowStart[col], rowStart[uvW - 1 - col]);
            }
        }
        for (int row = 0; row < uvH; ++row) {
            uint8_t* rowStart = vBuf + row * uvW;
            for (int col = 0; col < uvW / 2; ++col) {
                std::swap(rowStart[col], rowStart[uvW - 1 - col]);
            }
        }
    }

    if (filterVerticalFlip) {
        for (int row = 0; row < height / 2; ++row) {
            uint8_t* topRow = yBuf + row * width;
            uint8_t* bottomRow = yBuf + (height - 1 - row) * width;
            for (int col = 0; col < width; ++col) {
                std::swap(topRow[col], bottomRow[col]);
            }
        }
        for (int row = 0; row < uvH / 2; ++row) {
            uint8_t* topRow = uBuf + row * uvW;
            uint8_t* bottomRow = uBuf + (uvH - 1 - row) * uvW;
            for (int col = 0; col < uvW; ++col) {
                std::swap(topRow[col], bottomRow[col]);
            }
        }
        for (int row = 0; row < uvH / 2; ++row) {
            uint8_t* topRow = vBuf + row * uvW;
            uint8_t* bottomRow = vBuf + (uvH - 1 - row) * uvW;
            for (int col = 0; col < uvW; ++col) {
                std::swap(topRow[col], bottomRow[col]);
            }
        }
    }

    if (filterGaussian) {
        std::vector<uint8_t> tempY(ySize);
        for (int row = 1; row < height - 1; ++row) {
            for (int col = 1; col < width - 1; ++col) {
                int sum = 0;
                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        sum += yBuf[(row + dr) * width + (col + dc)];
                    }
                }
                tempY[row * width + col] = sum / 9;
            }
        }
        for (int col = 0; col < width; ++col) {
            tempY[col] = yBuf[col];
            tempY[(height - 1) * width + col] = yBuf[(height - 1) * width + col];
        }
        for (int row = 0; row < height; ++row) {
            tempY[row * width] = yBuf[row * width];
            tempY[row * width + width - 1] = yBuf[row * width + width - 1];
        }
        memcpy(yBuf, tempY.data(), ySize);
    }
}

// ==================== 窗口模式切换 ====================

void FFPlayerWindow::applyWindowModeStyle(bool fullScreenMode)
{
    if (fullScreenMode) {
        ui->menuBar->hide();
        // 全屏下 HUD 由 timer 控制显隐
        layout()->setContentsMargins(0, 0, 0, 0);
        ui->videoContainer->setStyleSheet("QFrame#videoContainer { background: #000000; border: none; }");
    } else {
        ui->menuBar->show();
        layout()->setContentsMargins(0, 0, 0, 0);
        ui->videoContainer->setStyleSheet("QFrame#videoContainer { background: #000000; border: none; }");
        // 窗口模式 HUD 始终可见
        ui->hudOverlay->setVisible(true);
    }
}

// ==================== 信号连接 ====================

void FFPlayerWindow::connectSignals()
{
    // 视频区域
    connect(ui->glWidget, &FFGLRenderWidget::mouseDoubleClick, this, &FFPlayerWindow::fullScreen);
    connect(ui->glWidget, &FFGLRenderWidget::mouseClick, this, &FFPlayerWindow::sendPauseEvent);

    // 进度条
    connect(ui->processSlider, &clickedHorizontalSlider::videoSliderChange, this, &FFPlayerWindow::sendSeekEvent);

    // 工具栏信号
    connect(ui->_toolFrame, &toolFrame::_pauseBtn_clicked, this, &FFPlayerWindow::sendPauseEvent);
    connect(ui->_toolFrame, &toolFrame::_volumeHorizontalSlider_valueChanged, this, &FFPlayerWindow::sendVolumeEvent);
    connect(ui->_toolFrame, &toolFrame::volumeStepRequested, this, &FFPlayerWindow::adjustVolumeByStep);
    connect(ui->_toolFrame, &toolFrame::speedButtonClicked, this, &FFPlayerWindow::sendSpeedEvent);
    connect(ui->_toolFrame, &toolFrame::_nextBtn_clicked, this, &FFPlayerWindow::onNextBtn_clicked);
    connect(ui->_toolFrame, &toolFrame::_prevBtn_clicked, this, &FFPlayerWindow::onPrevBtn_clicked);
    connect(ui->_toolFrame, &toolFrame::_videoListBtn_clicked, this, &FFPlayerWindow::on_videoListBtn_clicked);
    connect(ui->_toolFrame, &toolFrame::fullScreenCheckBox_toggled, this, &FFPlayerWindow::onFullScreen);
    connect(ui->_toolFrame, &toolFrame::screenShotCheckBox_toggled, this, &FFPlayerWindow::screenShot);
    connect(ui->_toolFrame, &toolFrame::_configBtn_clicked, this, &FFPlayerWindow::onConfigBtnClicked);

    // OpenGL渲染控件鼠标移动信号 - 用于全屏时显示HUD
    connect(ui->glWidget, &FFGLRenderWidget::mouseMoved, this, &FFPlayerWindow::onMouseMoved);

    // ===== 配置浮窗信号 — 图像滤镜/调节 =====
    connect(configWidget, &ConfigurationWidget::_grayCheckBox_toggled, this, [this](bool checked) {
        filterGray = checked;
        if (isPaused()) refreshCurrentFrame();
    });
    connect(configWidget, &ConfigurationWidget::_gassianCheckBox_toggled, this, [this](bool checked) {
        filterGaussian = checked;
        if (isPaused()) refreshCurrentFrame();
    });
    connect(configWidget, &ConfigurationWidget::_horizontalCheckBox_toggle, this, [this](bool checked) {
        filterHorizontalFlip = checked;
        if (isPaused()) refreshCurrentFrame();
    });
    connect(configWidget, &ConfigurationWidget::_verticalCheckBox_toggled, this, [this](bool checked) {
        filterVerticalFlip = checked;
        if (isPaused()) refreshCurrentFrame();
    });
    connect(configWidget, &ConfigurationWidget::_lightHorizontalSlider_valueChanged, this, [this](float value) {
        filterBrightness = static_cast<int>(value);
        if (isPaused()) refreshCurrentFrame();
    });
    connect(configWidget, &ConfigurationWidget::_contrastHorizontalSlider_valueChanged, this, [this](float value) {
        filterContrast = static_cast<int>(value);
        if (isPaused()) refreshCurrentFrame();
    });
    connect(configWidget, &ConfigurationWidget::_saturationHorizontalSlider_valueChanged, this, [this](float value) {
        filterSaturation = static_cast<int>(value);
        if (isPaused()) refreshCurrentFrame();
    });
}

// ==================== UI 状态更新 ====================

void FFPlayerWindow::updateHeaderState()
{
    if (url.empty()) {
        ui->menuStatus->setText(videoList.isEmpty() ? "请先添加视频" : "已就绪");
        return;
    }

    const QString fileName = QString::fromStdString(url).section("/", -1);
    ui->menuStatus->setText((playerEnd ? "播放结束" : "播放中") + QString(" - ") + fileName);
}

void FFPlayerWindow::updateSpeedChip(int index)
{
    static const QString speeds[] = {"1.0x", "1.25x", "1.5x", "2.0x", "0.5x"};
    if (index >= 0 && index < 5) {
        ui->_toolFrame->setSpeedIndex(index);
    }
}

void FFPlayerWindow::updateScreenModeChip(bool fullScreenMode)
{
    // 全屏状态已由 fullScreenCheckBox 管理，无需额外操作
    Q_UNUSED(fullScreenMode);
}

void FFPlayerWindow::updateListChip()
{
    ui->_toolFrame->setVideoListBtnText(playlistVisible ? "列表 关闭" : "列表");
}

void FFPlayerWindow::setVideoListVisible(bool visible)
{
    playlistVisible = visible;
    repositionPlaylist();
    updateListChip();
}

void FFPlayerWindow::changeUIState(QWidget *widget)
{
    widget->setEnabled(false);
    QTimer::singleShot(100, [widget]() {
        widget->setEnabled(true);
    });
}

// ==================== 截图 ====================

void FFPlayerWindow::screenShot(bool checked)
{
    if (!checked) return;

    if (lastYPlane.empty() || lastUPlane.empty() || lastVPlane.empty() || lastFrameWidth <= 0 || lastFrameHeight <= 0) {
        ui->_toolFrame->setScreenShotText("失败");
        ui->_toolFrame->setScreenShotChecked(false);
        QTimer::singleShot(1000, [this]() {
            ui->_toolFrame->setScreenShotText("截图");
            ui->_toolFrame->setScreenShotEnable(true);
        });
        return;
    }

    screenShotFlag = true;
    ui->_toolFrame->setScreenShotEnable(false);
    refreshCurrentFrame();
    QTimer::singleShot(500, [this]() {
        if (screenShotFlag) {
            ui->_toolFrame->setScreenShotText("失败");
            screenShotFlag = false;
            ui->_toolFrame->setScreenShotChecked(false);
            QTimer::singleShot(1000, [this]() {
                ui->_toolFrame->setScreenShotText("截图");
                ui->_toolFrame->setScreenShotEnable(true);
            });
        }
    });
}

void FFPlayerWindow::sendSpeedEvent(int index)
{
    static float speed[] = {1.0f, 1.25f, 1.5f, 2.0f, 0.5f};
    FFEvent *speedEv = new FFSpeedEvent(playerCtx, speed[index]);
    evQueue->enqueue(speedEv);
    updateSpeedChip(index);
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::saveScreenShot(uint8_t *yBuf, uint8_t *uBuf, uint8_t *vBuf, int width, int height)
{
    cv::Mat yuvImage(height + height / 2, width, CV_8UC1);
    memcpy(yuvImage.data, yBuf, width * height);
    memcpy(yuvImage.data + width * height, uBuf, width * height / 4);
    memcpy(yuvImage.data + width * height + width * height / 4, vBuf, width * height / 4);

    cv::Mat bgrImage;
    cv::cvtColor(yuvImage, bgrImage, cv::COLOR_YUV2BGR_I420);

    const QString currentTimeStr = QDateTime::currentDateTime().toString("yyyyMMddHHmmss");
    QDir dir;
    if (!dir.exists("../screenShot") && !dir.mkpath("../screenShot")) {
        std::cerr << "Failed to create screenShot folder!" << std::endl;
        return;
    }

    cv::imwrite("../screenShot/" + currentTimeStr.toStdString() + ".jpg", bgrImage);
    ui->_toolFrame->setScreenShotText("🖼 成功");
    changeUIState(ui->_toolFrame);

    QTimer::singleShot(400, [this]() {
        ui->_toolFrame->setScreenShotText("🖼 截图");
        ui->_toolFrame->setScreenShotChecked(false);
        ui->_toolFrame->setScreenShotEnable(true);
    });
}

void FFPlayerWindow::renderYUV(uint8_t *yBuf, uint8_t *uBuf, uint8_t *vBuf, int width, int height)
{
    const int ySize = width * height;
    const int uvSize = ySize / 4;
    lastFrameWidth = width;
    lastFrameHeight = height;
    lastYPlane.assign(yBuf, yBuf + ySize);
    lastUPlane.assign(uBuf, uBuf + uvSize);
    lastVPlane.assign(vBuf, vBuf + uvSize);

    // 在渲染前应用图像滤镜/调节
    applyImageFilters(yBuf, uBuf, vBuf, width, height);

    ui->glWidget->setYUVData(yBuf, uBuf, vBuf, width, height);

    if (screenShotFlag) {
        saveScreenShot(yBuf, uBuf, vBuf, width, height);
        screenShotFlag = false;
    }

    delete[] yBuf;
    delete[] uBuf;
    delete[] vBuf;
}

void FFPlayerWindow::showPlayerProcessSec(int curSec_)
{
    curSec = curSec_;
    const int hourCur = curSec / 3600;
    const int minuteCur = (curSec % 3600) / 60;
    const int secondCur = curSec % 60;

    const QString curTime = QString("%1:%2:%3 / %4:%5:%6")
            .arg(hourCur, 2, 10, QChar('0'))
            .arg(minuteCur, 2, 10, QChar('0'))
            .arg(secondCur, 2, 10, QChar('0'))
            .arg(totalH, 2, 10, QChar('0'))
            .arg(totalM, 2, 10, QChar('0'))
            .arg(totalS, 2, 10, QChar('0'));

    ui->timeLabel->setText(curTime);
    if (!sliderStop) {
        ui->processSlider->setValue(curSec);
    }
    updateHeaderState();
}

void FFPlayerWindow::initPlayerTotalSec(int totalSec_, float aspect)
{
    if (totalSec_ <= 0) {
        totalSec_ = 3600;
    }

    readyCount = 0;
    if (++readyCount == 1) {
        totalSec = totalSec_;
        totalH = totalSec / 3600;
        totalM = (totalSec % 3600) / 60;
        totalS = totalSec % 60;

        const QString totalTime = QString("%1:%2:%3 / %4:%5:%6")
                .arg(0, 2, 10, QChar('0'))
                .arg(0, 2, 10, QChar('0'))
                .arg(0, 2, 10, QChar('0'))
                .arg(totalH, 2, 10, QChar('0'))
                .arg(totalM, 2, 10, QChar('0'))
                .arg(totalS, 2, 10, QChar('0'));

        ui->timeLabel->setText(totalTime);
        ui->processSlider->setSliderRange(0, totalSec);
        ui->processSlider->setValue(0);
        ui->_toolFrame->setPauseBtnStatus(false);
        ui->_toolFrame->setVolumeSliderValue(80);
        ui->_toolFrame->setSpeedIndex(0);
        updateSpeedChip(0);
        readyCount = 0;
    }

    if (aspect != -1) {
        setAspect(aspect);
    }
    updateHeaderState();
}

void FFPlayerWindow::initVolumeSlider()
{
    ui->_toolFrame->initVolumeSlider();
}

bool FFPlayerWindow::openVideoFile(const QString &filePath)
{
    if (filePath.isEmpty()) {
        return false;
    }

    const QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        return false;
    }

    const QString absolutePath = fileInfo.absoluteFilePath();
    addNewVideoToList(absolutePath);
    sendStartEvent(absolutePath.toStdString());

    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    if (selectionModel) {
        selectionModel->clearSelection();
    }
    for (auto it = itemHashTable.begin(); it != itemHashTable.end(); ++it) {
        setItemFocus(it.key(), it.value() == absolutePath);
    }

    return true;
}

void FFPlayerWindow::sendVolumeEvent(int value)
{
    const double volume = value * 1.0 / 100;
    FFEvent *volumeEv = new FFVolumeEvent(playerCtx, volume);
    evQueue->enqueue(volumeEv);
}

void FFPlayerWindow::adjustVolumeByStep(int delta)
{
    const int value = std::max(0, std::min(100, ui->_toolFrame->getVolumeSliderValue() + delta));
    ui->_toolFrame->setVolumeSliderValue(value);
}

void FFPlayerWindow::setItemFocus(QStandardItem *item, bool status)
{
    QModelIndex targetIndex = videoListModel->indexFromItem(item);
    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    if (status) {
        selectionModel->select(targetIndex, QItemSelectionModel::Select);
    } else {
        selectionModel->select(targetIndex, QItemSelectionModel::Deselect);
    }
}

void FFPlayerWindow::banSlider()
{
    static QTimer timer;
    if (timer.isActive()) {
        timer.stop();
    }
    sliderStop = true;
    timer.start(1000);
    connect(&timer, &QTimer::timeout, this, [this]() {
        sliderStop = false;
    });
}

void FFPlayerWindow::on_addVideoBtn_clicked()
{
    const QString filePath = QFileDialog::getOpenFileName(
                this,
                "选择视频文件",
                QDir::homePath(),
                "视频文件 (*.mp4 *.avi *.mkv *.mov *.ts)");
    if (filePath.isEmpty()) {
        return;
    }

    openVideoFile(filePath);
}

void FFPlayerWindow::onFullScreen(bool checked)
{
    applyWindowModeStyle(checked);
    if (checked) {
        showFullScreen();
    } else {
        showNormal();
        ui->hudOverlay->setVisible(true);
        setCursor(Qt::ArrowCursor);
    }

    updateScreenModeChip(checked);
    updateListChip();
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::on_videoListBtn_clicked()
{
    setVideoListVisible(!playlistVisible);
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::onConfigBtnClicked()
{
    const bool shown = configWidget->isVisible();
    configVisible = !shown;
    repositionConfigPopover();
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::onPlaylistCloseClicked()
{
    setVideoListVisible(false);
}

void FFPlayerWindow::onPlayerEnd()
{
    playerEnd = true;
    ui->glWidget->setAudioVisualizer(false);
    updateHeaderState();
}

void FFPlayerWindow::setAspect(float aspect)
{
    ui->glWidget->setAspect(aspect);
}

void FFPlayerWindow::setBlackScreen()
{
    ui->glWidget->setBlackScreen();
}

void FFPlayerWindow::setAudioVisualizer(bool enable)
{
    ui->glWidget->setAudioVisualizer(enable);
}

void FFPlayerWindow::keyPressEvent(QKeyEvent *event)
{
    int sliderValue;
    int volumeValue;
    switch (event->key()) {
    case Qt::Key_Escape:
        ui->_toolFrame->setFullScreenChecked(false);
        break;
    case Qt::Key_F:
        ui->_toolFrame->setFullScreenChecked(true);
        break;
    case Qt::Key_Space:
        sendPauseEvent();
        break;
    case Qt::Key_Left:
        sliderValue = std::max(0, ui->processSlider->value() - 15);
        ui->processSlider->setValue(sliderValue);
        sendSeekEvent(sliderValue);
        banSlider();
        break;
    case Qt::Key_Right:
        sliderValue = std::min(totalSec, ui->processSlider->value() + 15);
        ui->processSlider->setValue(sliderValue);
        sendSeekEvent(sliderValue);
        banSlider();
        break;
    case Qt::Key_Down:
        volumeValue = std::max(0, ui->_toolFrame->getVolumeSliderValue() - 10);
        sendVolumeEvent(volumeValue);
        ui->_toolFrame->setVolumeSliderValue(volumeValue);
        break;
    case Qt::Key_Up:
        volumeValue = std::min(100, ui->_toolFrame->getVolumeSliderValue() + 10);
        sendVolumeEvent(volumeValue);
        ui->_toolFrame->setVolumeSliderValue(volumeValue);
        break;
    default:
        QWidget::keyPressEvent(event);
        break;
    }
}

void FFPlayerWindow::adjustVideo(int offset)
{
    const QString currentFilePath = QString::fromStdString(url);
    QModelIndex currentIndex;
    for (auto it = itemHashTable.begin(); it != itemHashTable.end(); ++it) {
        if (it.value() == currentFilePath) {
            currentIndex = videoListModel->indexFromItem(it.key());
            break;
        }
    }

    if (!currentIndex.isValid()) {
        return;
    }

    const QModelIndex nextIndex = videoListModel->index(currentIndex.row() + offset, currentIndex.column());
    if (!nextIndex.isValid()) {
        return;
    }

    QStandardItem *adjustedItem = videoListModel->itemFromIndex(nextIndex);
    const QString nextFilePath = itemHashTable[adjustedItem];
    sendStartEvent(nextFilePath.toStdString());

    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    selectionModel->clearSelection();
    setItemFocus(adjustedItem, true);
}

void FFPlayerWindow::onNextBtn_clicked()
{
    adjustVideo(1);
}

void FFPlayerWindow::onPrevBtn_clicked()
{
    adjustVideo(-1);
}

void FFPlayerWindow::sendStartEvent(const std::string &url_)
{
    url = url_;
    playerEnd = false;
    sliderStop = false;
    curSec = 0;
    ui->processSlider->setValue(0);
    ui->glWidget->setAudioVisualizer(false);

    FFEvent *startEv = new FFStartEvent(playerCtx, url);
    evQueue->enqueue(startEv);
    setOnListLabel(QString::fromStdString(url).section("/", -1));
}

void FFPlayerWindow::sendEndEvent()
{
    url.clear();
    FFEvent *endEv = new FFEndEvent(playerCtx);
    evQueue->enqueue(endEv);
    updateHeaderState();
}

void FFPlayerWindow::mouseMoveEvent(QMouseEvent *event)
{
    // 全屏模式下，鼠标移动直接触发显示逻辑
    if (ui->_toolFrame->fullScreenChecked()) {
        onMouseMoved();
    } else {
        // 小屏模式下，只有鼠标不在交互区域时才处理
        const bool flag = checkOnFrame();
        if (!flag) {
            onMouseMoved();
        }
    }
    QWidget::mouseMoveEvent(event);
}

void FFPlayerWindow::fullScreen()
{
    const bool isFull = !ui->_toolFrame->fullScreenChecked();
    applyWindowModeStyle(isFull);
    if (isFull) {
        showFullScreen();
        ui->hudOverlay->hide();
        ui->_toolFrame->setFullScreenChecked(true);
    } else {
        showNormal();
        ui->hudOverlay->show();
        ui->_toolFrame->setFullScreenChecked(false);
        setCursor(Qt::ArrowCursor);
    }

    updateScreenModeChip(isFull);
    updateListChip();
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::sendSeekEvent(int value)
{
    if (playerEnd) {
        return;
    }

    curSec = value;
    FFEvent *seekEv = new FFSeekEvent(playerCtx, value);
    evQueue->enqueue(seekEv);
    ui->processSlider->setValue(value);
    changeUIState(ui->processSlider);
}

void FFPlayerWindow::sendPauseEvent()
{
    FFEvent *pauseEv = new FFPauseEvent(playerCtx);
    evQueue->enqueue(pauseEv);
    changePauseUI();
}

void FFPlayerWindow::initPlayer()
{
    setMinimumSize(800, 600);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    initStyle();
    initVolumeSlider();
    connectSignals();
}

void FFPlayerWindow::changePauseUI()
{
    ui->_toolFrame->setPauseBtnStyle();
    changeUIState(ui->_toolFrame);
    changeUIState(ui->glWidget);
    refreshCurrentFrame();
    updateHeaderState();
}

void FFPlayerWindow::refreshCurrentFrame()
{
    if (lastYPlane.empty() || lastUPlane.empty() || lastVPlane.empty() || lastFrameWidth <= 0 || lastFrameHeight <= 0) {
        return;
    }

    const int ySize = lastFrameWidth * lastFrameHeight;
    const int uvSize = ySize / 4;
    uint8_t *yBuf = new uint8_t[ySize];
    uint8_t *uBuf = new uint8_t[uvSize];
    uint8_t *vBuf = new uint8_t[uvSize];

    memcpy(yBuf, lastYPlane.data(), ySize);
    memcpy(uBuf, lastUPlane.data(), uvSize);
    memcpy(vBuf, lastVPlane.data(), uvSize);

    renderYUV(yBuf, uBuf, vBuf, lastFrameWidth, lastFrameHeight);
}

bool FFPlayerWindow::isPaused() const
{
    return ui->_toolFrame->isPaused();
}

bool FFPlayerWindow::addNewVideoToList(const QString &filePath)
{
    if (videoList.contains(filePath)) {
        return false;
    }

    const QString fileName = filePath.section("/", -1);
    QStandardItem *item = new QStandardItem(fileName);
    item->setEditable(false);

    videoList.push_back(filePath);
    itemHashTable.insert(item, filePath);
    videoListModel->appendRow(item);

    if (videoList.size() == 1) {
        setItemFocus(item, true);
    }

    updateListChip();
    updateHeaderState();
    return true;
}

void FFPlayerWindow::onMouseMoved()
{
    // 只有全屏模式下才需要隐藏/显示逻辑
    if (!ui->_toolFrame->fullScreenChecked()) {
        // 小屏模式：确保鼠标和HUD始终可见
        setCursor(Qt::ArrowCursor);
        ui->hudOverlay->setVisible(true);
        return;
    }

    // 全屏模式：鼠标移动时显示 HUD 和鼠标
    ui->hudOverlay->setVisible(true);
    setCursor(Qt::ArrowCursor);

    // 重置隐藏计时器
    if (fullScreenTimer.isActive()) {
        fullScreenTimer.stop();
    }
    fullScreenTimer.start(3000);

    disconnect(&fullScreenTimer, &QTimer::timeout, nullptr, nullptr);
    connect(&fullScreenTimer, &QTimer::timeout, this, [this]() {
        // 只有全屏模式下才隐藏
        if (ui->_toolFrame->fullScreenChecked()) {
            // 检查鼠标是否在交互区域
            if (!checkOnFrame() && !configWidget->isVisible()) {
                ui->hudOverlay->setVisible(false);
                setCursor(Qt::BlankCursor);
            }
        }
    });
}

void FFPlayerWindow::setFullScreenState(bool flag)
{
    if (ui->_toolFrame->fullScreenChecked()) {
        ui->hudOverlay->setVisible(flag);
        setCursor(flag ? Qt::ArrowCursor : Qt::BlankCursor);
    }
}

bool FFPlayerWindow::checkOnFrame()
{
    QPoint pos = ui->_toolFrame->mapFromGlobal(QCursor::pos());
    if (pos.x() >= 0 && pos.y() >= 0 && pos.x() < ui->_toolFrame->width() && pos.y() < ui->_toolFrame->height()) {
        return true;
    }

    pos = ui->hudOverlay->mapFromGlobal(QCursor::pos());
    if (pos.x() >= 0 && pos.y() >= 0 && pos.x() < ui->hudOverlay->width() && pos.y() < ui->hudOverlay->height()) {
        return true;
    }

    pos = ui->playlistPanel->mapFromGlobal(QCursor::pos());
    if (pos.x() >= 0 && pos.y() >= 0 && pos.x() < ui->playlistPanel->width() && pos.y() < ui->playlistPanel->height()) {
        return true;
    }

    return false;
}

void FFPlayerWindow::setOnListLabel(const QString &text)
{
    ui->onListTabel->setText("正在播放: " + text);
    updateHeaderState();
}

void FFPlayerWindow::on_videoListView_doubleClicked(const QModelIndex &index)
{
    QStandardItem *item = videoListModel->itemFromIndex(index);
    const QString selectedPath = itemHashTable[item];
    openVideoFile(selectedPath);
}

void FFPlayerWindow::removeVideoFromList(QStandardItem *item)
{
    if (item == nullptr) {
        qDebug() << "item 不存在，当前为空";
        return;
    }

    const QString filePath = itemHashTable[item];
    for (auto it = videoList.begin(); it != videoList.end(); ++it) {
        if (*it == filePath) {
            videoList.erase(it);
            break;
        }
    }
    for (auto it = itemHashTable.begin(); it != itemHashTable.end(); ++it) {
        if (*it == filePath) {
            itemHashTable.erase(it);
            break;
        }
    }

    const QModelIndex index = videoListModel->indexFromItem(item);
    if (index.isValid()) {
        videoListModel->removeRow(index.row());
    } else {
        qWarning() << "无法删除，Item 无效";
        return;
    }

    updateListChip();
    updateHeaderState();
}

void FFPlayerWindow::on_deleteVideoBtn_clicked()
{
    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    const QModelIndexList selectedIndexes = selectionModel->selectedIndexes();

    for (const QModelIndex &index : selectedIndexes) {
        QStandardItem *item = videoListModel->itemFromIndex(index);
        const QString selectedPath = itemHashTable[item];

        if (url == selectedPath.toStdString()) {
            setOnListLabel("无");
            sendEndEvent();
        }
        removeVideoFromList(item);
    }
}
