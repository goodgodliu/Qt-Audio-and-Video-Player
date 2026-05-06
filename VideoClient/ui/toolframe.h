#ifndef TOOLFRAME_H
#define TOOLFRAME_H

#include <QFrame>
#include<QDebug>
#include<QEvent>

#include"clientstylesheet.h"

// UI命名空间
namespace Ui {
class toolFrame;
}

/**
 * @brief 播放器工具栏类
 * 功能：提供播放器的核心控制界面
 * 包含：播放/暂停、上一曲/下一曲、音量调节、倍速切换、清晰度切换、
 *       配置面板打开、全屏、截图等功能
 * 作用：将用户的操作通过信号发送给主窗口，实现界面与业务逻辑解耦
 */
class toolFrame : public QFrame
{
    Q_OBJECT

signals:
    // 音量滑块数值改变信号，value：0~100，由on_volumeHorizontalSlider_valueChanged发出信号
    void _volumeHorizontalSlider_valueChanged(int value);

    // 播放/暂停按钮点击信号，pauseStatus：true=暂停，false=播放，
    //由on_pauseBtn_clicked发出，与FFPlayerWindow::sendPauseEvent绑定
    void _pauseBtn_clicked(bool pauseStatus);

    // 下一曲按钮点击信号，on_nextBtn_clicked发出，FFPlayerWindow::onNextBtn_clicked相绑定
    void _nextBtn_clicked();

    // 上一曲按钮点击信号，on_prevBtn_clicked发出信号
    void _prevBtn_clicked();

    // 配置按钮点击信号（打开画面设置面板），弃用
    void _configBtn_clicked();

    // 清晰度切换信号，index：0=原画,1=标清,2=流畅，弃用
    void scaleButtonClicked(int index);

    // 倍速切换信号，index：0=1.0,1=1.25,2=1.5,3=2.0,4=0.5,on_speedButton_clicked发出
    void speedButtonClicked(int index);

    // 全屏复选框状态切换信号，由on_fullScreenCheckBox_toggled函数发出
    void fullScreenCheckBox_toggled(bool checked);

    // 截图复选框状态切换信号，由on_screenShotCheckBox_toggled发出
    void screenShotCheckBox_toggled(bool checked);

public:
    // 构造函数：初始化工具栏界面
    explicit toolFrame(QWidget *parent = nullptr);

    // 析构函数：释放UI资源
    ~toolFrame()override;

    // 初始化音量滑块（范围、默认值）
    void initVolumeSlider();

    // 设置音量滑块是否可用
    void setVolumSliderEnable(bool status);

    // 设置音量滑块当前值
    void setVolumeSliderValue(int value);

    // 设置播放/暂停按钮状态
    void setPauseBtnStatus(bool status);

    // 更新播放/暂停按钮样式（切换图标/文字）
    void setPauseBtnStyle();

    // 获取当前音量滑块值
    int getVolumeSliderValue();

    // 获取暂停按钮显示文字
    QString getPauseBtnText();

    // 隐藏配置按钮
    void hideConfigurationBtn();

    // 设置清晰度索引
    void setScaleIndex(int index);

    // 设置倍速索引
    void setSpeedIndex(int index);

    // 设置全屏复选框选中状态
    void setFullScreenChecked(bool enable);

    // 设置截图复选框选中状态
    void setScreenShotChecked(bool enable);

    // 设置全屏控件是否可用
    void setFullScreenEnable(bool checked);

    // 设置截图控件是否可用
    void setScreenShotEnable(bool checked);

    // 设置截图按钮显示文字
    void setScreenShotText(QString str);

    // 获取全屏复选框是否选中
    bool fullScreenChecked();

private slots:
    // 播放/暂停按钮点击槽函数
    void on_pauseBtn_clicked();

    // 音量滑块值改变槽函数
    void on_volumeHorizontalSlider_valueChanged(int value);

    // 下一曲按钮点击槽函数
    void on_nextBtn_clicked();

    // 上一曲按钮点击槽函数
    void on_prevBtn_clicked();

    // 倍速按钮点击槽函数
    void on_speedButton_clicked();

    // 全屏复选框状态切换槽函数
    void on_fullScreenCheckBox_toggled(bool checked);

    // 截图复选框状态切换槽函数
    void on_screenShotCheckBox_toggled(bool checked);

private:
    Ui::toolFrame *ui;             // UI界面对象指针

    int scaleIndex = 0;            // 清晰度索引（0=原画,1=标清,2=流畅）
    int speedIndex = 0;             // 倍速索引

    // 清晰度文字数组
    QString scaleStr[3] = { "原画","标清","流畅" };
    // 倍速文字数组
    QString speedStr[5] = {"1.0","1.25","1.5","2.0","0.5"};

private:
    // 设置工具栏样式（皮肤、颜色、字体）
    void setQSS();

    bool pauseStatus;               // 播放状态：true=暂停，false=播放
};

#endif // TOOLFRAME_H
