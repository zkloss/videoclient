#ifndef CLIENTSTYLESHEET_H
#define CLIENTSTYLESHEET_H

#include <QString>

/* ==================================================
 * Minimal White Theme — macOS 风格极简白主题
 * 配套 HUD 悬浮控制栏、浮动画廊面板
 * ================================================== */

// ========== macOS 菜单栏红/黄/绿圆点 ==========
namespace menuBarStyle {
static const QString trafficRed =
    "QLabel {"
    "background: #ff5f57;"
    "border: 1px solid #e0443e;"
    "border-radius: 6px;"
    "}";
static const QString trafficYellow =
    "QLabel {"
    "background: #ffbd2e;"
    "border: 1px solid #dfa123;"
    "border-radius: 6px;"
    "}";
static const QString trafficGreen =
    "QLabel {"
    "background: #28c840;"
    "border: 1px solid #1bab31;"
    "border-radius: 6px;"
    "}";
}  // namespace menuBarStyle

// ========== HUD 底部悬浮控制栏（视频画面叠加层） ==========
namespace hudStyle {

// HUD 整体背景 — 半透明暗色，毛玻璃效果（无 blur 时用纯半透明）
static const QString overlayFrame =
    "QFrame#hudOverlay {"
    "background: rgba(0,0,0,0.22);"
    "border: none;"
    "border-radius: 10px;"
    "}";

// HUD 进度条 - 极细白色
static const QString progressSlider =
    "QSlider::groove:horizontal {"
    "border: none;"
    "height: 3px;"
    "background: rgba(255,255,255,0.2);"
    "border-radius: 2px;"
    "}"
    "QSlider::sub-page:horizontal {"
    "background: rgba(255,255,255,0.7);"
    "border-radius: 2px;"
    "}"
    "QSlider::handle:horizontal {"
    "width: 12px;"
    "height: 12px;"
    "margin: -5px 0;"
    "border: 2px solid #ffffff;"
    "border-radius: 6px;"
    "background: #ffffff;"
    "}";

// HUD 时间标签
static const QString timeLabel =
    "QLabel {"
    "font: 500 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: rgba(255,255,255,0.6);"
    "background: transparent;"
    "border: none;"
    "}";

// HUD 通用按钮 — 透明背景，hover 亮起
static const QString hudBtn =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.75);"
    "border: none;"
    "border-radius: 6px;"
    "padding: 6px 10px;"
    "font: 500 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "}"
    "QPushButton:hover {"
    "background: rgba(255,255,255,0.1);"
    "color: #ffffff;"
    "}"
    "QPushButton:pressed {"
    "background: rgba(255,255,255,0.15);"
    "}";

// HUD 播放/暂停按钮 — 圆形，半透明白底
static const QString playBtn =
    "QPushButton {"
    "background: rgba(255,255,255,0.15);"
    "color: #ffffff;"
    "border: none;"
    "border-radius: 18px;"
    "font-size: 26px;"
    "}"
    "QPushButton:hover {"
    "background: rgba(255,255,255,0.25);"
    "}"
    "QPushButton:pressed {"
    "background: rgba(255,255,255,0.3);"
    "}";

static const QString pauseBtn = playBtn;  // 同款样式

// HUD 上/下一首按钮 — 方形透明
static const QString skipBtn =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.65);"
    "border: none;"
    "border-radius: 6px;"
    "font-size: 26px;"
    "padding: 6px 8px;"
    "}"
    "QPushButton:hover {"
    "color: #ffffff;"
    "background: rgba(255,255,255,0.08);"
    "}";

// HUD 音量滑条 — 细线白色
static const QString volumeSlider =
    "QSlider::groove:horizontal {"
    "border: none;"
    "height: 3px;"
    "background: rgba(255,255,255,0.15);"
    "border-radius: 2px;"
    "}"
    "QSlider::sub-page:horizontal {"
    "background: rgba(255,255,255,0.5);"
    "border-radius: 2px;"
    "}"
    "QSlider::handle:horizontal {"
    "width: 12px;"
    "height: 12px;"
    "margin: -5px 0;"
    "border: none;"
    "border-radius: 6px;"
    "background: #ffffff;"
    "}";

// HUD 分隔线
static const QString separator =
    "QFrame {"
    "background: rgba(255,255,255,0.1);"
    "border: none;"
    "}";

// HUD 音量 ± 按钮
static const QString volBtn =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.5);"
    "border: none;"
    "border-radius: 4px;"
    "font-size: 25px;"
    "padding: 2px 6px;"
    "}"
    "QPushButton:hover {"
    "color: #ffffff;"
    "background: rgba(255,255,255,0.06);"
    "}";

// HUD 音量标签
static const QString volLabel =
    "QLabel {"
    "color: rgba(255,255,255,0.5);"
    "font-size: 25px;"
    "background: transparent;"
    "border: none;"
    "}";

// HUD 音量图标
static const QString volIcon =
    "QLabel {"
    "color: rgba(255,255,255,0.4);"
    "font-size: 26px;"
    "background: transparent;"
    "border: none;"
    "}";

}  // namespace hudStyle

// ========== 右侧浮动画廊面板（播放列表） ==========
namespace playlistStyle {

static const QString panel =
    "QFrame#playlistPanel {"
    "background: rgba(255,255,255,0.85);"
    "border: none;"
    "border-radius: 0px;"
    "}";

static const QString header =
    "QLabel {"
    "font: 600 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #1d1d1f;"
    "background: transparent;"
    "border: none;"
    "}";

static const QString nowPlaying =
    "QLabel {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #86868b;"
    "background: transparent;"
    "border: none;"
    "}";

static const QString listView =
    "QListView {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #1d1d1f;"
    "background: transparent;"
    "border: none;"
    "padding: 4px;"
    "outline: none;"
    "}"
    "QListView::item {"
    "padding: 8px 12px;"
    "margin: 2px 4px;"
    "border-radius: 8px;"
    "}"
    "QListView::item:selected {"
    "background: rgba(0,0,0,0.05);"
    "color: #1d1d1f;"
    "}"
    "QListView::item:hover {"
    "background: rgba(0,0,0,0.03);"
    "}";

static const QString addBtn =
    "QPushButton {"
    "background: #0071e3;"
    "color: #ffffff;"
    "border: none;"
    "border-radius: 8px;"
    "padding: 8px 16px;"
    "font: 500 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "}"
    "QPushButton:hover {"
    "background: #0077ed;"
    "}"
    "QPushButton:pressed {"
    "background: #0068d4;"
    "}";

static const QString delBtn =
    "QPushButton {"
    "background: rgba(0,0,0,0.02);"
    "color: #515154;"
    "border: 1px solid rgba(0,0,0,0.06);"
    "border-radius: 8px;"
    "padding: 8px 16px;"
    "font: 500 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "}"
    "QPushButton:hover {"
    "background: rgba(0,0,0,0.04);"
    "}";

}  // namespace playlistStyle

// ========== 配置弹出浮窗 ==========
namespace configPopupStyle {

static const QString panel =
    "QFrame#configWidget {"
    "background: rgba(30,30,30,0.88);"
    "border: 1px solid rgba(255,255,255,0.06);"
    "border-radius: 12px;"
    "}";

static const QString title =
    "QLabel {"
    "font: 600 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: rgba(255,255,255,0.6);"
    "background: transparent;"
    "border: none;"
    "letter-spacing: 0.5px;"
    "}";

static const QString label =
    "QLabel {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: rgba(255,255,255,0.4);"
    "background: transparent;"
    "border: none;"
    "}";

static const QString slider =
    "QSlider::groove:horizontal {"
    "border: none;"
    "height: 3px;"
    "background: rgba(255,255,255,0.1);"
    "border-radius: 2px;"
    "}"
    "QSlider::sub-page:horizontal {"
    "background: rgba(255,255,255,0.3);"
    "border-radius: 2px;"
    "}"
    "QSlider::handle:horizontal {"
    "width: 12px;"
    "height: 12px;"
    "margin: -5px 0;"
    "border: none;"
    "border-radius: 6px;"
    "background: #ffffff;"
    "}";

static const QString filterChip =
    "QPushButton {"
    "padding: 4px 12px;"
    "border-radius: 12px;"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: rgba(255,255,255,0.5);"
    "background: rgba(255,255,255,0.06);"
    "border: none;"
    "}"
    "QPushButton:hover {"
    "background: rgba(255,255,255,0.1);"
    "}"
    "QPushButton:checked {"
    "background: #0071e3;"
    "color: #ffffff;"
    "}";

}  // namespace configPopupStyle

// ========== 旧的命名空间（保持向后兼容，更新为极简白风格） ==========

namespace toolFrameStyle {
// 播放按钮 — 用于 HUD 暂停状态（圆形白色半透明）
static QString playButtonStytle =
    "QPushButton {"
    "background: rgba(255,255,255,0.15);"
    "color: #ffffff;"
    "border: none;"
    "border-radius: 18px;"
    "}"
    "QPushButton:hover {"
    "background: rgba(255,255,255,0.25);"
    "}"
    "QPushButton:pressed {"
    "background: rgba(255,255,255,0.3);"
    "}";

// 暂停按钮
static QString pauseButtonStytle =
    "QPushButton {"
    "background: rgba(255,255,255,0.15);"
    "color: #ffffff;"
    "border: none;"
    "border-radius: 18px;"
    "}"
    "QPushButton:hover {"
    "background: rgba(255,255,255,0.25);"
    "}"
    "QPushButton:pressed {"
    "background: rgba(255,255,255,0.3);"
    "}";

static QString frameStytle =
    "QFrame {"
    "background: transparent;"
    "border: none;"
    "}";

static QString buttonStytle =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.75);"
    "border: none;"
    "border-radius: 6px;"
    "padding: 6px 10px;"
    "font: 500 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "}"
    "QPushButton:hover {"
    "background: rgba(255,255,255,0.1);"
    "color: #ffffff;"
    "}"
    "QPushButton:pressed {"
    "background: rgba(255,255,255,0.15);"
    "}";

static QString compactButtonStyle =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.5);"
    "border: none;"
    "border-radius: 4px;"
    "font-size: 25px;"
    "padding: 2px 6px;"
    "}"
    "QPushButton:hover {"
    "color: #ffffff;"
    "background: rgba(255,255,255,0.06);"
    "}";

static QString videoListButtonStytle = buttonStytle;

// 上/下一首 — 使用 skipBtn 样式
static QString prevButtonStytle =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.65);"
    "border: none;"
    "border-radius: 6px;"
    "font-size: 26px;"
    "padding: 6px 8px;"
    "}"
    "QPushButton:hover {"
    "color: #ffffff;"
    "background: rgba(255,255,255,0.08);"
    "}";

static QString nextButtonStytle =
    "QPushButton {"
    "background: transparent;"
    "color: rgba(255,255,255,0.65);"
    "border: none;"
    "border-radius: 6px;"
    "font-size: 26px;"
    "padding: 6px 8px;"
    "}"
    "QPushButton:hover {"
    "color: #ffffff;"
    "background: rgba(255,255,255,0.08);"
    "}";

static QString configButtonStytle = buttonStytle;

static QString smallLabelStytle =
    "QLabel {"
    "font: 500 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: rgba(255,255,255,0.5);"
    "background: transparent;"
    "border: none;"
    "}";

static QString voulmeLabelStytle =
    "QLabel {"
    "color: rgba(255,255,255,0.5);"
    "font-size: 25px;"
    "background: transparent;"
    "border: none;"
    "}";

static QString speedLabelStytle = smallLabelStytle;
static QString comboBoxStyle = buttonStytle;

static QString volumeSliderStyle =
    "QSlider::groove:horizontal {"
    "border: none;"
    "height: 3px;"
    "background: rgba(255,255,255,0.15);"
    "border-radius: 2px;"
    "}"
    "QSlider::sub-page:horizontal {"
    "background: rgba(255,255,255,0.5);"
    "border-radius: 2px;"
    "}"
    "QSlider::handle:horizontal {"
    "width: 12px;"
    "height: 12px;"
    "margin: -5px 0;"
    "border: none;"
    "border-radius: 6px;"
    "background: #ffffff;"
    "}";
}  // namespace toolFrameStyle

// ========== 配置面板样式（独立窗口/浮窗） ==========
namespace configurationStyle {
static QString labelStytle =
    "QLabel {"
    "font: 700 32px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #1d1d1f;"
    "background: transparent;"
    "}";

static QString smallLabelStytle =
    "QLabel {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #86868b;"
    "background: transparent;"
    "}";

static QString checkBoxStyle =
    "QCheckBox {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #1d1d1f;"
    "padding: 6px 12px;"
    "background: #ffffff;"
    "border: 1px solid rgba(0,0,0,0.06);"
    "border-radius: 8px;"
    "spacing: 6px;"
    "}"
    "QCheckBox:hover {"
    "background: #f5f5f5;"
    "}"
    "QCheckBox::indicator {"
    "width: 14px;"
    "height: 14px;"
    "border: 1px solid #c0c0c0;"
    "border-radius: 7px;"
    "background: #fff;"
    "}"
    "QCheckBox::indicator:checked {"
    "background: #0071e3;"
    "border-color: #0071e3;"
    "}";

static QString sliderStyle =
    "QSlider::groove:horizontal {"
    "border: none;"
    "height: 4px;"
    "background: rgba(0,0,0,0.06);"
    "border-radius: 2px;"
    "}"
    "QSlider::sub-page:horizontal {"
    "background: #0071e3;"
    "border-radius: 2px;"
    "}"
    "QSlider::handle:horizontal {"
    "width: 14px;"
    "height: 14px;"
    "margin: -5px 0;"
    "border: 2px solid #ffffff;"
    "border-radius: 7px;"
    "background: #0071e3;"
    "}";
}  // namespace configurationStyle

// ========== 原生控件样式（部分保持兼容） ==========
namespace nativeWidgetStyle {
static QString frameStytle =
    "QFrame {"
    "background: transparent;"
    "border: none;"
    "}";

static QString addVideoStyle =
    "QPushButton {"
    "background: #0071e3;"
    "color: #ffffff;"
    "border: none;"
    "border-radius: 8px;"
    "padding: 8px 16px;"
    "font: 500 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "}"
    "QPushButton:hover {"
    "background: #0077ed;"
    "}"
    "QPushButton:pressed {"
    "background: #0068d4;"
    "}";

static QString deleteVideoStyle =
    "QPushButton {"
    "background: rgba(0,0,0,0.02);"
    "color: #515154;"
    "border: 1px solid rgba(0,0,0,0.06);"
    "border-radius: 8px;"
    "padding: 8px 16px;"
    "font: 500 25px 'Microsoft YaHei', -apple-system, sans-serif;"
    "}"
    "QPushButton:hover {"
    "background: rgba(0,0,0,0.04);"
    "}";

static QString labelStytle =
    "QLabel {"
    "font: 700 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #1d1d1f;"
    "background: transparent;"
    "border: none;"
    "}";

static QString smallLabelStytle =
    "QLabel {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #86868b;"
    "background: transparent;"
    "border: none;"
    "}";

static QString onListLabelStyle =
    "QLabel {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #86868b;"
    "background: transparent;"
    "border: none;"
    "}";

static QString checkBoxStyle = configurationStyle::checkBoxStyle;
static QString recordCheckBoxStyle = configurationStyle::checkBoxStyle;
static QString comboBoxStyle = toolFrameStyle::buttonStytle;

static QString listViewStyle =
    "QListView {"
    "font: 24px 'Microsoft YaHei', -apple-system, sans-serif;"
    "color: #1d1d1f;"
    "background: transparent;"
    "border: none;"
    "padding: 4px;"
    "outline: none;"
    "}"
    "QListView::item {"
    "padding: 8px 12px;"
    "margin: 2px 4px;"
    "border-radius: 8px;"
    "}"
    "QListView::item:selected {"
    "background: rgba(0,0,0,0.05);"
    "color: #1d1d1f;"
    "}"
    "QListView::item:hover {"
    "background: rgba(0,0,0,0.03);"
    "}";

static QString scrollAreaStyle = frameStytle;
static QString videoSliderStyle = configurationStyle::sliderStyle;
}  // namespace nativeWidgetStyle

// ========== 其他命名空间（保留，使用极简白基础样式） ==========
namespace modifyPasswordWidgetStyle {
static QString lineEditStyle = "";
static QString buttonStytle = toolFrameStyle::buttonStytle;
static QString labelStytle = nativeWidgetStyle::smallLabelStytle;
static QString labelStytle2 = nativeWidgetStyle::labelStytle;
}

namespace registerWidgetStyle {
static QString lineEditStyle = "";
static QString buttonStytle = toolFrameStyle::buttonStytle;
static QString labelStytle = nativeWidgetStyle::smallLabelStytle;
static QString labelStytle2 = nativeWidgetStyle::labelStytle;
}

namespace loginWidgetStyle {
static QString lineEditStyle = "";
static QString buttonStytle = toolFrameStyle::buttonStytle;
static QString labelStytle = nativeWidgetStyle::smallLabelStytle;
static QString labelStytle2 = nativeWidgetStyle::labelStytle;
}

namespace userHeadWidgetStyle {
static QString lineEditStyle = "";
static QString lineEditStyle2 = "";
static QString buttonStytle = toolFrameStyle::buttonStytle;
static QString labelStytle = nativeWidgetStyle::smallLabelStytle;
}

namespace userWidgetStyle {
static QString lineEditStyle = "";
static QString buttonStytle = toolFrameStyle::buttonStytle;
static QString labelStytle = nativeWidgetStyle::smallLabelStytle;
static QString checkBoxStyle = configurationStyle::checkBoxStyle;
static QString radioButtonStyle = configurationStyle::checkBoxStyle;
}

namespace videoMainWindowStyle {
static QString buttonStytle = toolFrameStyle::buttonStytle;
static QString labelStyle = nativeWidgetStyle::labelStytle;
}

#endif // CLIENTSTYLESHEET_H
