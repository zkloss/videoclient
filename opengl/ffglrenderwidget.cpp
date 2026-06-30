#include "ffglrenderwidget.h"
#include<QMouseEvent>
#include <cmath>
#include <QTimer>
#include <QLibrary>
#include <time.h>

// 顶点数据（位置(x,y) + 纹理坐标(u,v)）
const QVector<float> FFGLRenderWidget::vertices = {
    -1.0f,  1.0f,  0.0f, 0.0f,  // 顶点0：左上
    -1.0f, -1.0f,  0.0f, 1.0f,  // 顶点1：左下
    1.0f, -1.0f,  1.0f, 1.0f,  // 顶点2：右下
    1.0f,  1.0f,  1.0f, 0.0f   // 顶点3：右上
};

const QVector<unsigned int> FFGLRenderWidget::indices = {0, 1, 2, 3};

FFGLRenderWidget::FFGLRenderWidget(QWidget *parent) : QOpenGLWidget(parent) {
    setMinimumSize(400,300);
    setMouseTracking(true);  // 启用鼠标跟踪，即使不按下也能收到移动事件
}

FFGLRenderWidget::~FFGLRenderWidget() {
    makeCurrent();
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vboVertice);
    glDeleteBuffers(1, &ebo);
    glDeleteTextures(1, &yTexture);
    glDeleteTextures(1, &uTexture);
    glDeleteTextures(1, &vTexture);
    if (visualizerVAO) {
        glDeleteVertexArrays(1, &visualizerVAO);
    }
    if (visualizerVBO) {
        glDeleteBuffers(1, &visualizerVBO);
    }
    doneCurrent();
}

void FFGLRenderWidget::setAspect(float aspect_)
{
    aspect = aspect_;
}

void FFGLRenderWidget::setBlackScreen()
{
    makeCurrent();

    // 配置纹理参数并初始化为黑色YUV数据
    uint8_t yData = 0;    // Y分量全0
    uint8_t uData = 128;  // U分量全128
    uint8_t vData = 128;  // V分量全128

    // 初始化Y纹理
    glBindTexture(GL_TEXTURE_2D, yTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &yData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // 初始化U纹理
    glBindTexture(GL_TEXTURE_2D, uTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &uData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // 初始化V纹理
    glBindTexture(GL_TEXTURE_2D, vTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &vData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    update();

    doneCurrent();
}

void FFGLRenderWidget::initializeGL() {
    initializeOpenGLFunctions();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // 初始化缓冲对象
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vboVertice);
    glGenBuffers(1, &ebo);

    // 配置顶点数据
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vboVertice);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // 设置顶点属性指针
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // 解绑VAO
    glBindVertexArray(0);

    // 初始化纹理
    glGenTextures(1, &yTexture);
    glGenTextures(1, &uTexture);
    glGenTextures(1, &vTexture);

    //初始绑定为黑屏
    // 配置纹理参数并初始化为黑色YUV数据
    uint8_t yData = 0;    // Y分量全0
    uint8_t uData = 128;  // U分量全128
    uint8_t vData = 128;  // V分量全128

    // 初始化Y纹理
    glBindTexture(GL_TEXTURE_2D, yTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &yData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // 初始化U纹理
    glBindTexture(GL_TEXTURE_2D, uTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &uData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // 初始化V纹理
    glBindTexture(GL_TEXTURE_2D, vTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, 1, 1, 0, GL_RED, GL_UNSIGNED_BYTE, &vData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // 加载着色器
    if (!shaderProgram.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaderSource/source.vert") ||
            !shaderProgram.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaderSource/source.frag") ||
            !shaderProgram.link()) {
        qCritical() << "Shader error:" << shaderProgram.log();
    }

    // 初始化音频可视化的VAO和VBO
    glGenVertexArrays(1, &visualizerVAO);
    glGenBuffers(1, &visualizerVBO);

    // 简单的四边形顶点数据
    float quadVertices[] = {
        -1.0f,  1.0f,
        -1.0f, -1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f
    };

    glBindVertexArray(visualizerVAO);
    glBindBuffer(GL_ARRAY_BUFFER, visualizerVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // 创建简单的着色器程序用于音频可视化
    QString vertexShaderSource = "#version 450 core\n"
        "layout(location = 0) in vec2 aPos;\n"
        "void main() {\n"
        "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
        "}";

    QString fragmentShaderSource = "#version 450 core\n"
        "out vec4 FragColor;\n"
        "uniform vec3 color;\n"
        "void main() {\n"
        "    FragColor = vec4(color, 1.0);\n"
        "}";

    if (!visualizerShader.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource) ||
        !visualizerShader.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource) ||
        !visualizerShader.link()) {
        qCritical() << "Visualizer shader error:" << visualizerShader.log();
    }

    // 创建半透明着色器
    QString transparentVertexShaderSource = "#version 450 core\n"
        "layout(location = 0) in vec2 aPos;\n"
        "void main() {\n"
        "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
        "}";

    QString transparentFragmentShaderSource = "#version 450 core\n"
        "out vec4 FragColor;\n"
        "uniform vec4 color;\n"
        "void main() {\n"
        "    FragColor = color;\n"
        "}";

    if (!transparentShader.addShaderFromSourceCode(QOpenGLShader::Vertex, transparentVertexShaderSource) ||
        !transparentShader.addShaderFromSourceCode(QOpenGLShader::Fragment, transparentFragmentShaderSource) ||
        !transparentShader.link()) {
        qCritical() << "Transparent shader error:" << transparentShader.log();
    }
}
void FFGLRenderWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT);

    if (audioVisualizerEnabled) {
        drawAudioVisualizer();
        return;
    }

    shaderProgram.bind();

    // 设置视口
    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

    // 绑定纹理
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, yTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, uTexture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, vTexture);

    shaderProgram.setUniformValue("yTexture", 0);
    shaderProgram.setUniformValue("uTexture", 1);
    shaderProgram.setUniformValue("vTexture", 2);

    // 绘制四边形
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLE_FAN, 4, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);

    shaderProgram.release();
}

void FFGLRenderWidget::resizeGL(int w, int h) {
    const float targetAspect = aspect;
    const float currentAspect = static_cast<float>(w) / h;

    if (currentAspect > targetAspect) {
        // 窗口过宽，左右加黑边
        viewportWidth = static_cast<int>(h * targetAspect);
        viewportHeight = h;
        viewportX = (w - viewportWidth) / 2;
        viewportY = 0;
    } else {
        // 窗口过高，上下加黑边
        viewportWidth = w;
        viewportHeight = static_cast<int>(w / targetAspect);
        viewportX = 0;
        viewportY = (h - viewportHeight) / 2;
    }
}

void FFGLRenderWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton){
        emit mouseDoubleClick();
    }

    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void FFGLRenderWidget::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton){
        emit mouseClick();
    }

    QOpenGLWidget::mousePressEvent(event);
}

void FFGLRenderWidget::mouseMoveEvent(QMouseEvent *event)
{
    emit mouseMoved();  // 发出鼠标移动信号
    QOpenGLWidget::mouseMoveEvent(event);
}


void FFGLRenderWidget::setYUVData(uint8_t *yData, uint8_t *uData, uint8_t *vData, int width, int height) {
    makeCurrent();

    uint8_t *outYData = nullptr;
    uint8_t *outUData = nullptr;
    uint8_t *outVData = nullptr;


    // 上传Y分量
    glBindTexture(GL_TEXTURE_2D, yTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, yData);

    // 上传UV分量（宽高各减半）
    int uvWidth = width / 2;
    int uvHeight = height / 2;
    glBindTexture(GL_TEXTURE_2D, uTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, uvWidth, uvHeight, 0, GL_RED, GL_UNSIGNED_BYTE, uData);
    glBindTexture(GL_TEXTURE_2D, vTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, uvWidth, uvHeight, 0, GL_RED, GL_UNSIGNED_BYTE, vData);

    update();
    doneCurrent();

    delete[] outYData;
    delete[] outUData;
    delete[] outVData;

}

void FFGLRenderWidget::setAudioVisualizer(bool enable) {
    if (enable) {
        if (!audioVisualizerEnabled) {
            visualizerFrame = 0;
            if (!visualizerTimer) {
                visualizerTimer = new QTimer(this);
                connect(visualizerTimer, SIGNAL(timeout()), this, SLOT(updateVisualizer()));
            }
            visualizerTimer->start(30); // 提高帧率，使动画更流畅
        }
    } else {
        if (visualizerTimer) {
            visualizerTimer->stop();
        }
    }
    audioVisualizerEnabled = enable;
    update();
}

void FFGLRenderWidget::updateVisualizer() {
    visualizerFrame++;
    update();
}

void FFGLRenderWidget::drawAudioVisualizer() {
    int w = width();
    int h = height();

    glViewport(0, 0, w, h);

    // 绘制黑色背景
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // 计算当前帧，用于动画效果
    int frame = visualizerFrame;

    // 封面跳动效果参数
    float boxSize = std::min(w, h) / 6.0f; // 增大封面尺寸
    float maxScale = 1.5f; // 增大最大缩放比例
    float minScale = 0.6f; // 减小最小缩放比例

    // 绘制跳动的封面
    float centerX = 0.0f;
    float centerY = 0.0f;

    // 计算缩放因子，基于正弦波实现跳动效果
    float scale = minScale + (sin(frame * 0.2) + 1.0f) * 0.5f * (maxScale - minScale); // 增加频率，使跳动更快
    float currentSize = boxSize * scale;

    // 渐变色效果
    float intensity = (sin(frame * 0.1) + 1.0f) * 0.5f;
    float r = 0.8f + intensity * 0.2f;
    float g = 0.4f + intensity * 0.3f;
    float b = 0.9f + intensity * 0.1f;

    // 绘制封面矩形
    visualizerShader.bind();
    visualizerShader.setUniformValue("color", r, g, b);

    // 计算缩放矩阵
    float scaleX = currentSize / w * 2;
    float scaleY = currentSize / h * 2;

    // 使用变换矩阵绘制缩放后的矩形
    glBindVertexArray(visualizerVAO);

    // 手动计算变换后的顶点
    float scaledVertices[] = {
        centerX - scaleX, centerY + scaleY,
        centerX - scaleX, centerY - scaleY,
        centerX + scaleX, centerY - scaleY,
        centerX + scaleX, centerY + scaleY
    };

    // 更新VBO数据
    glBindBuffer(GL_ARRAY_BUFFER, visualizerVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(scaledVertices), scaledVertices, GL_DYNAMIC_DRAW);

    // 绘制四边形
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    // 绘制中心圆点
    // 使用点精灵或简单的四边形模拟圆点
    float dotSize = 15.0f;
    float dotScaleX = dotSize / w * 2;
    float dotScaleY = dotSize / h * 2;

    float dotVertices[] = {
        centerX - dotScaleX, centerY + dotScaleY,
        centerX - dotScaleX, centerY - dotScaleY,
        centerX + dotScaleX, centerY - dotScaleY,
        centerX + dotScaleX, centerY + dotScaleY
    };

    visualizerShader.setUniformValue("color", 1.0f, 1.0f, 1.0f);
    glBufferData(GL_ARRAY_BUFFER, sizeof(dotVertices), dotVertices, GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    // 绘制脉冲效果
    float pulseScale = 1.0f + (sin(frame * 0.3) + 1.0f) * 0.3f;
    float pulseSize = currentSize * pulseScale;
    float pulseScaleX = pulseSize / w * 2;
    float pulseScaleY = pulseSize / h * 2;

    float pulseVertices[] = {
        centerX - pulseScaleX, centerY + pulseScaleY,
        centerX - pulseScaleX, centerY - pulseScaleY,
        centerX + pulseScaleX, centerY - pulseScaleY,
        centerX + pulseScaleX, centerY + pulseScaleY
    };

    // 使用半透明着色器
    transparentShader.bind();
    transparentShader.setUniformValue("color", r, g, b, 0.3f);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pulseVertices), pulseVertices, GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glBindVertexArray(0);
}
