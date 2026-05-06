#include "clickedhorizontalslider.h"

clickedHorizontalSlider::clickedHorizontalSlider(QWidget *parent)
    :QSlider(parent)
{
    setSingleStep(1); //当你用 ← → 方向键按一下时，滑块只动 1 个单位。
    setPageStep(0); //设置翻页步长 = 0（禁用）
    setValue(0); //初始大小
    setRange(0,100); //初始范围

    sliderSelected = false;
}

//设置范围
void clickedHorizontalSlider::setSliderRange(int min, int max)
{
    setRange(min,max);
}

//获取滑块选择状态
bool clickedHorizontalSlider::isSliderSelected()
{
    return this->sliderSelected;
}

//设置滑块状态
void clickedHorizontalSlider::setSliderSelected(bool status)
{
    this->sliderSelected = status;
}

//鼠标按下
void clickedHorizontalSlider::mousePressEvent(QMouseEvent *event)
{
    //左键按下
    if(event->button() == Qt::LeftButton){
        pressPos = event->pos(); //坐标
        sliderSelected = true;
    }

    QSlider::mousePressEvent(event); //调用父类 QSlider 的原生按下事件
}

//鼠标释放
void clickedHorizontalSlider::mouseReleaseEvent(QMouseEvent *event)
{
    //左键放开
    if(event->button() == Qt::LeftButton){
        //鼠标松开的 X 坐标 除以进度条总宽度 乘以进度条最大值
        int value = static_cast<int>(1.0 * event->pos().x() / width() * maximum());  //获得位置对应的值
        emit videoSliderChange(value); //发出信号，把计算好的进度值发送给播放器。
    }

    QSlider::mouseReleaseEvent(event); //调用父类的鼠标松开事件，保留原生滑块功能。

}












