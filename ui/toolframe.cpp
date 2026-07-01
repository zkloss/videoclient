#include "toolframe.h"
#include "ui_toolframe.h"
#include <QSizePolicy>

toolFrame::toolFrame(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::toolFrame)
{
    ui->setupUi(this);
    setQSS();
    pauseStatus = false;
    // videoListBtn 手动连接（auto-connect 在某些 Qt 版本无效）
    connect(ui->videoListBtn, &QPushButton::clicked, this, &toolFrame::on_videoListBtn_clicked);
    // configBtn 靠 auto-connect（手动连接会导致重复触发 toggle）
}

void toolFrame::setVolumeSliderValue(int value)
{
    ui->volumeHorizontalSlider->setValue(value);
    ui->volumeDisplay->setText(QString::number(value));
    ui->volumeIcon->setText(value > 0 ? "VOL" : "MUTE");
}

void toolFrame::setPauseBtnStatus(bool status)
{
    this->pauseStatus = status;
    if (pauseStatus) {
        ui->pauseBtn->setStyleSheet(toolFrameStyle::playButtonStytle);
        ui->pauseBtn->setText(QString(QChar(0x25B6)));
    } else {
        ui->pauseBtn->setStyleSheet(toolFrameStyle::pauseButtonStytle);
        ui->pauseBtn->setText(QString(QChar(0x23F8)));
    }
}

void toolFrame::setPauseBtnStyle()
{
    pauseStatus ^= 1;
    if (pauseStatus) {
        ui->pauseBtn->setStyleSheet(toolFrameStyle::playButtonStytle);
        ui->pauseBtn->setText(QString(QChar(0x25B6)));
    } else {
        ui->pauseBtn->setStyleSheet(toolFrameStyle::pauseButtonStytle);
        ui->pauseBtn->setText(QString(QChar(0x23F8)));
    }
}

int toolFrame::getVolumeSliderValue()
{
    return ui->volumeHorizontalSlider->value();
}

QString toolFrame::getPauseBtnText()
{
    return ui->pauseBtn->text();
}

bool toolFrame::isPaused() const
{
    return pauseStatus;
}

void toolFrame::hideConfigurationBtn()
{
    // 现在 configBtn 默认可见
}

void toolFrame::setSpeedIndex(int index)
{
    speedIndex = index;
    ui->speedButton->setText(speedStr[speedIndex] + "x");
}

void toolFrame::setFullScreenChecked(bool checked)
{
    ui->fullScreenCheckBox->setChecked(checked);
}

void toolFrame::setScreenShotChecked(bool checked)
{
    ui->screenShotCheckBox->setChecked(checked);
}

void toolFrame::setFullScreenEnable(bool enable)
{
    ui->fullScreenCheckBox->setEnabled(enable);
}

void toolFrame::setScreenShotEnable(bool enable)
{
    ui->screenShotCheckBox->setEnabled(enable);
}

void toolFrame::setScreenShotText(QString str)
{
    ui->screenShotCheckBox->setText(str);
}

void toolFrame::setVideoListBtnText(const QString &text)
{
    ui->videoListBtn->setText(text);
}

bool toolFrame::fullScreenChecked()
{
    return ui->fullScreenCheckBox->isChecked();
}

// 初始化音量滑动条
void toolFrame::initVolumeSlider()
{
    ui->volumeHorizontalSlider->setRange(0, 100);
    ui->volumeHorizontalSlider->setSingleStep(1);
    ui->volumeHorizontalSlider->setValue(80);
    ui->volumeHorizontalSlider->setPageStep(10);
    ui->volumeDisplay->setText("80");
}

void toolFrame::setVolumSliderEnable(bool status)
{
    ui->volumeHorizontalSlider->setEnabled(status);
}

toolFrame::~toolFrame()
{
    delete ui;
}

void toolFrame::setQSS()
{
    // 设置所有按钮、滑块、标签的 HUD 风格

    // 按钮统一使用 hudBtn 风格
    const QString &hudBtnStyle = hudStyle::hudBtn;
    const QString &hudCheckBoxStyle = R"(
        QCheckBox {
        background: transparent;
        color: rgba(255,255,255,0.75);
        border: none;
        border-radius: 6px;
        padding: 6px 10px;
        font: 500 24px 'Microsoft YaHei', -apple-system, sans-serif;
        spacing: 0px;
        }
        QCheckBox:hover {
        background: rgba(255,255,255,0.1);
        color: #ffffff;
        }
        QCheckBox::indicator {
        width: 0px;
        height: 0px;
        border: none;
        }
        QCheckBox:checked {
        color: #ffffff;
        background: rgba(255,255,255,0.1);
        }
        )";

    this->setStyleSheet("QFrame { background: transparent; border: none; }");
    ui->pauseBtn->setStyleSheet(toolFrameStyle::pauseButtonStytle);
    ui->prevBtn->setStyleSheet(toolFrameStyle::prevButtonStytle);
    ui->nextBtn->setStyleSheet(toolFrameStyle::nextButtonStytle);
    ui->speedButton->setStyleSheet(hudBtnStyle);
    ui->videoListBtn->setStyleSheet(hudBtnStyle);
    ui->configBtn->setStyleSheet(hudBtnStyle);
    ui->screenShotCheckBox->setStyleSheet(hudCheckBoxStyle);
    ui->fullScreenCheckBox->setStyleSheet(hudCheckBoxStyle);
    ui->volumeIcon->setStyleSheet(hudStyle::volIcon);
    ui->volumeDownBtn->setStyleSheet(toolFrameStyle::compactButtonStyle);
    ui->volumeUpBtn->setStyleSheet(toolFrameStyle::compactButtonStyle);
    ui->volumeHorizontalSlider->setStyleSheet(toolFrameStyle::volumeSliderStyle);
    ui->volumeDisplay->setStyleSheet(hudStyle::volLabel);
    ui->sep1->setStyleSheet(hudStyle::separator);
}

void toolFrame::on_pauseBtn_clicked()
{
    emit _pauseBtn_clicked(pauseStatus);
}

void toolFrame::on_volumeHorizontalSlider_valueChanged(int value)
{
    ui->volumeDisplay->setText(QString::number(value));
    ui->volumeIcon->setText(value > 0 ? "VOL" : "MUTE");
    emit _volumeHorizontalSlider_valueChanged(value);
}

void toolFrame::on_volumeDownBtn_clicked()
{
    emit volumeStepRequested(-10);
}

void toolFrame::on_volumeUpBtn_clicked()
{
    emit volumeStepRequested(10);
}

void toolFrame::on_nextBtn_clicked()
{
    emit _nextBtn_clicked();
}

void toolFrame::on_prevBtn_clicked()
{
    emit _prevBtn_clicked();
}

void toolFrame::on_videoListBtn_clicked()
{
    emit _videoListBtn_clicked();
}

void toolFrame::on_configBtn_clicked()
{
    emit _configBtn_clicked();
}

void toolFrame::on_speedButton_clicked()
{
    speedIndex = (speedIndex + 1) % 5;
    ui->speedButton->setText(speedStr[speedIndex] + "x");
    emit speedButtonClicked(speedIndex);
}

void toolFrame::on_fullScreenCheckBox_toggled(bool checked)
{
    emit fullScreenCheckBox_toggled(checked);
}

void toolFrame::on_screenShotCheckBox_toggled(bool checked)
{
    emit screenShotCheckBox_toggled(checked);
}
