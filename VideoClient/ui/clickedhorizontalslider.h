#ifndef CLICKEDHORIZONTALSLIDER_H
#define CLICKEDHORIZONTALSLIDER_H

#include<QSlider>
#include<QMouseEvent>
#include<QDebug>
#include<QObject>

/**
 * @class clickedHorizontalSlider
 * @brief 自定义水平滑动条（继承QSlider）
 * @details 专门用于视频播放器进度条，增强了鼠标点击、拖拽、选中状态的功能
 *          解决原生QSlider点击不跳转、无法判断是否正在拖拽的问题
 */
class clickedHorizontalSlider : public QSlider
{
    Q_OBJECT // Qt信号槽必须宏

signals:
    // 滑动条值改变信号（视频进度调整），在mouseReleaseEvent被发出，
    void videoSliderChange(int64_t value);

public:
    clickedHorizontalSlider(QWidget* parent = nullptr);

    /**
     * @brief 设置滑动条范围
     * @param min 最小值（如0）
     * @param max 最大值（如视频总时长）
     */
    void setSliderRange(int min,int max);
    bool isSliderSelected(); //获取滑动条是否被鼠标选中（是否正在拖拽）
    void setSliderSelected(bool status); //设置滑动条选中状态

protected:
    /**
     * @brief 重写鼠标按下事件
     * @param event 鼠标事件
     */
   void mousePressEvent(QMouseEvent*event)override;

   /**
    * @brief 重写鼠标释放事件
    * @param event 鼠标事件
    */
   void mouseReleaseEvent(QMouseEvent*event) override;


private:
    QPoint pressPos;  // 鼠标按下时的坐标位置
    bool sliderSelected;   // 滑动条是否被选中（拖拽中标记）
};

#endif // CLICKEDHORIZONTALSLIDER_H
