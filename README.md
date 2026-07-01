# VideoClient

一个基于 Qt + FFmpeg + OpenGL 的本地视频播放器项目。

这个项目目前主要面向桌面端本地播放，包含基础播放器能力，以及一些练手性质的图像调节和界面功能。

## 功能特性

- 支持本地视频文件播放
- 支持播放 / 暂停 / 拖动进度 / 音量调节
- 支持播放列表
- 支持倍速播放
- 支持全屏切换
- 支持截图
- 支持亮度、对比度、饱和度等图像调节
- 支持灰度、模糊、水平翻转、垂直翻转
- 支持 Windows 下将播放器注册到视频文件“打开方式”

## 技术栈

- Qt Widgets
- Qt Multimedia
- FFmpeg
- OpenGL
- OpenCV

## 项目结构

```text
main/        程序入口
ui/          界面与交互逻辑
render/      音视频渲染
decoder/     音视频解码
demuxer/     解封装
queue/       队列与缓冲
thread/      线程相关
timer/       播放时钟与计时控制
event/       播放控制事件
opengl/      OpenGL 显示相关
tools/       样式与工具代码
packaging/   Windows 打包与安装脚本
picture/     图标和资源图片
```

## 开发环境

建议环境：

- Windows
- Qt Creator
- Qt 5 / Qt Widgets 环境
- MinGW

项目文件为：

- [videoclient.pro](E:\qtproject\videoclient\videoclient.pro)

## 编译说明

1. 使用 Qt Creator 打开 `videoclient.pro`
2. 检查 Qt 和编译器套件是否正确
3. 选择 `Debug` 或 `Release`
4. 直接构建并运行

注意：

- 项目依赖 `include/` 和 `lib/` 下自带的相关头文件与库
- Windows 下工程中已经包含图标资源和安装脚本配置

## 打包说明

项目提供了 Inno Setup 安装脚本：

- [packaging/VideoClient.iss](E:\qtproject\videoclient\packaging\VideoClient.iss)

大致流程：

1. 先使用 `Release` 模式编译项目
2. 确认生成 `VideoClient.exe`
3. 使用 Inno Setup 打开 `VideoClient.iss`
4. 编译生成安装包

## 当前说明

这是一个以播放器实现和界面练习为主的项目，当前更适合本地学习、课程设计、个人练手和功能扩展。

如果你在使用过程中遇到问题，可以根据源码里的：

- `main.cpp`
- `ui/ffplayerwindow.cpp`
- `ui/toolframe.cpp`

这些文件优先查看主要流程。
