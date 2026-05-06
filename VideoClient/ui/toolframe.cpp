#include "toolframe.h"
#include "ui_toolframe.h"

toolFrame::toolFrame(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::toolFrame)
{
    ui->setupUi(this);
    setQSS();
    pauseStatus =false;
}



void toolFrame::setVolumeSliderValue(int value)
{
    ui->volumeHorizontalSlider->setValue(value);
}

// 设置播放/暂停按钮的状态
// status = true  → 代表【当前是暂停状态】→ 按钮应该显示【播放图标】
// status = false → 代表【当前是播放状态】→ 按钮应该显示【暂停图标】
void toolFrame::setPauseBtnStatus(bool status)
{
    // 1. 把传入的状态保存到成员变量里，记录现在是播放还是暂停
    this->pauseStatus = status;
    if(pauseStatus){
        ui->pauseBtn->setStyleSheet(toolFrameStyle::playButtonStytle);
    }
    else{
        ui->pauseBtn->setStyleSheet(toolFrameStyle::pauseButtonStytle);
    }
}

void toolFrame::setPauseBtnStyle()
{

    // 1. 切换状态：0变1，1变0（播放 ↔ 暂停）
    pauseStatus^=1;

    if(pauseStatus){
        ui->pauseBtn->setStyleSheet(toolFrameStyle::playButtonStytle);
    }
    else{
        ui->pauseBtn->setStyleSheet(toolFrameStyle::pauseButtonStytle);
    }
}



int toolFrame::getVolumeSliderValue()
{
    return ui->volumeHorizontalSlider->value();
}

// 获取播放/暂停按钮上的文字
QString toolFrame::getPauseBtnText()
{
    return ui->pauseBtn->text();
}

void toolFrame::hideConfigurationBtn()
{
    //    ui->configBtn->hide();
}

void toolFrame::setScaleIndex(int index)
{
    // 把外部传进来的画质编号，保存到成员变量里
    scaleIndex = index;
    //    ui->scaleButton->setText(scaleStr[scaleIndex]);
}

void toolFrame::setSpeedIndex(int index)
{
    // 1. 把传进来的倍速编号存起来（记录当前是几倍速）
    speedIndex = index;
    // 2. 把对应文字显示到按钮上
    ui->speedButton->setText(speedStr[speedIndex]);
}

// 设置【全屏复选框】是否勾选
// checked = true  → 打勾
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
    ui->screenShotCheckBox->setEnabled(enable);
}

void toolFrame::setScreenShotEnable(bool enable)
{
    ui->screenShotCheckBox->setEnabled(enable);
}

void toolFrame::setScreenShotText(QString str)
{
    ui->screenShotCheckBox->setText(str);
}
// 获取全屏复选框的勾选状态
bool toolFrame::fullScreenChecked()
{
    return ui->fullScreenCheckBox->isChecked();
}


//初始化音量滑动条
void toolFrame::initVolumeSlider()
{
    ui->volumeHorizontalSlider->setRange(0,100); // 1. 设置音量范围：最小 0，最大 100
    ui->volumeHorizontalSlider->setSingleStep(1); // 2. 单步步长：按键盘 ← → 一次动 1 格
    ui->volumeHorizontalSlider->setValue(80); // 3. 默认音量：一打开就是 80（中等偏大）
    ui->volumeHorizontalSlider->setPageStep(10); // 4. 翻页步长：按 PageUp / PageDown 一次动 10 格
}

void toolFrame::setVolumSliderEnable(bool status)
{
    // 给音量滑块设置“启用/禁用”状态
    ui->volumeHorizontalSlider->setEnabled(status);
}


toolFrame::~toolFrame()
{
    delete ui;
}

void toolFrame::setQSS()
{
    this->setStyleSheet(toolFrameStyle::frameStytle);
    ui->pauseBtn->setStyleSheet(toolFrameStyle::pauseButtonStytle);
    ui->videoListBtn->setStyleSheet(toolFrameStyle::videoListButtonStytle);
    ui->nextBtn->setStyleSheet(toolFrameStyle::nextButtonStytle);
    ui->prevBtn->setStyleSheet(toolFrameStyle::prevButtonStytle);
    //    ui->configBtn->setStyleSheet(toolFrameStyle::configButtonStytle);
    ui->volumeLabel->setStyleSheet(toolFrameStyle::voulmeLabelStytle);
    ui->speedLabel->setStyleSheet(toolFrameStyle::speedLabelStytle);
    //    ui->videoScaleLabel->setStyleSheet(toolFrameStyle::scaleLabelStytle);
    ui->speedButton->setStyleSheet(toolFrameStyle::buttonStytle);
    //    ui->scaleButton->setStyleSheet(toolFrameStyle::buttonStytle);
    ui->volumeHorizontalSlider->setStyleSheet(toolFrameStyle::volumeSliderStyle);
    ui->fullScreenCheckBox->setStyleSheet(nativeWidgetStyle::checkBoxStyle);
    ui->screenShotCheckBox->setStyleSheet(nativeWidgetStyle::checkBoxStyle);
}



//按钮一点，发个信号告诉主窗口 现在要切换播放 / 暂停！
void toolFrame::on_pauseBtn_clicked()
{
    emit _pauseBtn_clicked(pauseStatus);
}

void toolFrame::on_volumeHorizontalSlider_valueChanged(int value)
{
    emit _volumeHorizontalSlider_valueChanged(value);
}

// 音量滑块被拖动、数值发生变化时，自动调用的槽函数
void toolFrame::on_nextBtn_clicked()
{
    // 发出信号，把最新的音量值传给主窗口
    emit _nextBtn_clicked();
}

void toolFrame::on_prevBtn_clicked()
{
    emit _prevBtn_clicked();
}




void toolFrame::on_speedButton_clicked()
{
    // 1. 倍速索引 +1，并且循环在 0~4 之间（因为一共5档倍速）
    speedIndex =   (++speedIndex) %=5;
    // 2. 把按钮文字更新成当前倍速（例如 1.0、1.25）
    ui->speedButton->setText(speedStr[speedIndex]);
    // 3. 发信号告诉主窗口：现在倍速切换到第几档了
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
