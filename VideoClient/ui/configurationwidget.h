#ifndef CONFIGURATIONWIDGET_H
#define CONFIGURATIONWIDGET_H

#include <QWidget>
#include <QPaintEvent>
#include <QPainter>

#include"clientstylesheet.h"
// 引入UI命名空间
namespace Ui {
class ConfigurationWidget;
}
/**
 * @brief 配置窗口类
 * 功能：提供音视频播放器的画面调节与控制界面
 * 包含：亮度、饱和度、对比度调节滑块
 *       灰度、去噪、高斯模糊、水平/垂直翻转、全屏等功能开关
 * 作用：将用户的UI操作转化为信号，发送给播放器核心逻辑处理
 */
class ConfigurationWidget : public QWidget
{
    Q_OBJECT  // Qt 信号槽宏，必须添加

signals:
    // ==================== 画面参数调节信号 ====================
    // 亮度滑块值改变信号，value：0~100
    void _lightHorizontalSlider_valueChanged(float value);

    // 饱和度滑块值改变信号
    void _saturationHorizontalSlider_valueChanged(float value);

    // 对比度滑块值改变信号
    void _contrastHorizontalSlider_valueChanged(float value);

    // ==================== 画面特效开关信号 ====================
    // 高斯模糊开关信号
    void _gassianCheckBox_toggled(bool checkedFlag);

    // 全屏显示开关信号
    void _fullScreenCheckBox_toggled(bool checked);

    // 垂直翻转开关信号
    void _verticalCheckBox_toggled(bool checked);

    // 水平翻转开关信号（命名笔误，少一个d）
    void _horizontalCheckBox_toggle(bool checked);

    // 图像降噪开关信号
    void _denoiseCheckBox_toggled(bool checked);

    // 灰度模式开关信号
    void _grayCheckBox_toggled(bool checked);

public:
    // 构造函数：初始化配置界面
    explicit ConfigurationWidget(QWidget *parent = nullptr);

    // 析构函数：释放UI资源
    ~ConfigurationWidget();

    // 初始化所有配置项：滑块恢复50，所有复选框恢复未选中
    void initConfiguration();

protected:
    // 重写绘制事件：绘制窗口自定义内边框，增强界面美观度
    void paintEvent(QPaintEvent *event);

private slots:
    // ==================== 滑块自动关联槽函数 ====================
    // 亮度滑块值改变槽函数
    void on_lightHorizontalSlider_valueChanged(int value);

    // 饱和度滑块值改变槽函数
    void on_saturationHorizontalSlider_valueChanged(int value);

    // 对比度滑块值改变槽函数
    void on_contrastHorizontalSlider_valueChanged(int value);

    // ==================== 复选框自动关联槽函数 ====================
    // 高斯模糊复选框状态切换
    void on_gassianCheckBox_toggled(bool checked);

    // 全屏复选框状态切换
    void on_fullScreenCheckBox_toggled(bool checked);

    // 垂直翻转复选框状态切换
    void on_verticalCheckBox_toggled(bool checked);

    // 水平翻转复选框状态切换
    void on_horizontalCheckBox_toggled(bool checked);

    // 灰度模式复选框状态切换
    void on_grayCheckBox_toggled(bool checked);

    // 图像降噪复选框状态切换
    void on_denoiseCheckBox_toggled(bool checked);

private:
    Ui::ConfigurationWidget *ui;  // UI 界面对象指针

private:
    // 设置界面样式表（QSS），统一美化所有控件
    void setQSS();

    // 初始化滑块：设置范围0~100，默认值50
    void setSilder();
};

#endif // CONFIGURATIONWIDGET_H
