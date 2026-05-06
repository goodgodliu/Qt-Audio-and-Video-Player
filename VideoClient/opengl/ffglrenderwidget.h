#ifndef FFGLRENDERWIDGET_H
#define FFGLRENDERWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLShaderProgram>
#include <QVector>
#include <QOpenGLTexture>
#include <QOpenGLFunctions_4_5_Core>

class FFGLRenderWidget : public QOpenGLWidget, protected QOpenGLFunctions_4_5_Core
{
    Q_OBJECT

signals:
    //鼠标双击信号，完全由 Qt 自动实现，mouseDoubleClickEvent发出
    void mouseDoubleClick();
    void mouseClick(); //鼠标单击信号，由mousePressEvent发出
public:
    explicit FFGLRenderWidget(QWidget *parent = nullptr);
    ~FFGLRenderWidget() override;
    void setAspect(float aspect_);
    void setBlackScreen(); //手动把视频画面强制变成纯黑色

public slots:
    /**
     * @brief 接收并渲染YUV420格式的视频数据
     * @param yData Y分量数据指针（亮度），分辨率为width*height
     * @param uData U分量数据指针（色度），分辨率为(width/2)*(height/2)
     * @param vData V分量数据指针（色度），分辨率为(width/2)*(height/2)
     * @param width 视频宽度
     * @param height 视频高度
     * @details 该函数会将Y/U/V数据分别上传到对应的OpenGL纹理，然后触发paintGL更新画面
     */
    void setYUVData(uint8_t *yData, uint8_t *uData, uint8_t *vData, int width, int height);

protected:
    /**
     * @brief OpenGL初始化函数（重写QOpenGLWidget虚函数）
     * @details 初始化OpenGL上下文、清空颜色、创建VAO/VBO/EBO、配置顶点属性、初始化纹理、加载着色器程序
     *          该函数在控件第一次显示时自动调用
     */
    void initializeGL() override;
    void paintGL() override; //OpenGL初始化函数（重写QOpenGLWidget虚函数），把 YUV 数据 → 用 OpenGL 画成你看到的视频画面。
    void resizeGL(int w, int h) override; //让视频永远保持正确比例，不被拉伸、不变形，窗口怎么拉都正常显示
    void mouseDoubleClickEvent(QMouseEvent*event)override;
    void mousePressEvent(QMouseEvent*event)override;
    void initShaders();
private:
    /**
     * @brief 顶点数据（静态常量）
     * @details 包含4个顶点，每个顶点存储：2个位置坐标(x,y) + 2个纹理坐标(u,v)
     *          顶点顺序：左上、左下、右下、右上，用于绘制带纹理的四边形
     */
    static const QVector<float> vertices;
    /**
     * @brief 索引数据（静态常量）
     * @details 索引顺序：0(左上)、1(左下)、2(右下)、3(右上)，用于GL_TRIANGLE_FAN绘制四边形
     */
    static const QVector<unsigned int> indices;

    GLuint vao = 0, vboVertice = 0, ebo = 0;
    GLuint yTexture;
    GLuint uTexture;
    GLuint vTexture;
    QOpenGLShaderProgram shaderProgram;

    // 视口参数
    float aspect = 16.0f /9;
    int viewportX = 0;
    int viewportY = 0;
    int viewportWidth = 0;
    int viewportHeight = 0;
};

#endif // FFGLRENDERWIDGET_H
