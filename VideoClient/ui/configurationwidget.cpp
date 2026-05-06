#include "configurationwidget.h"
#include "ui_configurationwidget.h"

ConfigurationWidget::ConfigurationWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ConfigurationWidget)
{
    ui->setupUi(this); // 1. 加载UI界面（把你设计的按钮、滑块、标签全部显示出来）
    setQSS(); // 2. 给所有控件设置样式（换皮肤：颜色、字体、外观）
    setSilder(); // 3. 初始化滑块（范围0~100，默认值50）
    setFixedSize(QSize(600,400)); // 4. 固定窗口大小 600x400，不能拉伸也不能缩小
    ui->configLabel->setAlignment(Qt::AlignCenter); // 5. 让标题“设置”两个字居中显示
}

ConfigurationWidget::~ConfigurationWidget()
{
    delete ui;
}

//初始化正常
void ConfigurationWidget::initConfiguration()
{
    // ==================== 画面调节滑块恢复默认值 50 ====================
    ui->contrastHorizontalSlider->setValue(50);
    ui->lightHorizontalSlider->setValue(50);
    ui->saturationHorizontalSlider->setValue(50);

    // ==================== 功能开关全部恢复为 未选中(关闭) 状态 ====================
    ui->gassianCheckBox->setChecked(false);
    ui->fullScreenCheckBox->setChecked(false);
    ui->denoiseCheckBox->setChecked(false);
    ui->horizontalCheckBox->setChecked(false);
    ui->verticalCheckBox->setChecked(false);
    ui->grayCheckBox->setChecked(false);

}

void ConfigurationWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);

    painter.setPen(Qt::black);
    painter.setBrush(Qt::NoBrush);

    QRect rect = this->rect();
    int offset = 5;
    QRect innerRect(rect.x() + offset, rect.y() + offset, rect.width() - 2 * offset, rect.height() - 2 * offset);
    painter.drawRect(innerRect);

    QWidget::paintEvent(event);
}

//设置QSS
void ConfigurationWidget::setQSS()
{

    // 给【大标题标签】设置样式（比如“设置”两个字）
    ui->configLabel->setStyleSheet(configurationStyle::labelStytle);

    // 给【小标签】统一设置样式（亮度、饱和度、对比度 文字）
    ui->lightLabel->setStyleSheet(configurationStyle::smallLabelStytle);
    ui->contrastLabel->setStyleSheet(configurationStyle::smallLabelStytle);
    ui->saturationLabel->setStyleSheet(configurationStyle::smallLabelStytle);

    // 给【所有复选框】统一设置皮肤（灰度、模糊、翻转等开关）
    ui->grayCheckBox->setStyleSheet(configurationStyle::checkBoxStyle);
    ui->gassianCheckBox->setStyleSheet(configurationStyle::checkBoxStyle);
    ui->denoiseCheckBox->setStyleSheet(configurationStyle::checkBoxStyle);
    ui->verticalCheckBox->setStyleSheet(configurationStyle::checkBoxStyle);
    ui->horizontalCheckBox->setStyleSheet(configurationStyle::checkBoxStyle);
    ui->fullScreenCheckBox->setStyleSheet(configurationStyle::checkBoxStyle);

    // 给【所有滑块】统一设置皮肤（亮度、饱和度、对比度调节条）
    ui->contrastHorizontalSlider->setStyleSheet(configurationStyle::sliderStyle);
    ui->lightHorizontalSlider->setStyleSheet(configurationStyle::sliderStyle);
    ui->saturationHorizontalSlider->setStyleSheet(configurationStyle::sliderStyle);

}

//给三个滑块（亮度、饱和度、对比度）设置范围和默认值，让它们一打开就处于正常状态
void ConfigurationWidget::setSilder()
{
    ui->contrastHorizontalSlider->setRange(0,100);
    ui->contrastHorizontalSlider->setValue(50);

    ui->lightHorizontalSlider->setRange(0,100);
    ui->lightHorizontalSlider->setValue(50);

    ui->saturationHorizontalSlider->setRange(0,100);
    ui->saturationHorizontalSlider->setValue(50);
}

//改变亮度 用户拖动亮度滑块 → Qt 自动调用这个函数 → 函数把亮度值发给主窗口 → 主窗口真正修改画面亮度。
void ConfigurationWidget::on_lightHorizontalSlider_valueChanged(int value)
{
    emit _lightHorizontalSlider_valueChanged(value);
}

//饱和度
void ConfigurationWidget::on_saturationHorizontalSlider_valueChanged(int value)
{
    emit _saturationHorizontalSlider_valueChanged(value);
}

//对比度
/*
用户拖动饱和度滑块
          ↓
自动调用 on_saturationHorizontalSlider_valueChanged(value)
          ↓
函数里发送信号：_saturationHorizontalSlider_valueChanged(value)
          ↓
主窗口收到信号 → 真正修改视频饱和度
*/
void ConfigurationWidget::on_contrastHorizontalSlider_valueChanged(int value)
{
    emit _contrastHorizontalSlider_valueChanged(value);
}


//高斯模糊
void ConfigurationWidget::on_gassianCheckBox_toggled(bool checked)
{
    emit _gassianCheckBox_toggled(checked);
}

//全屏
void ConfigurationWidget::on_fullScreenCheckBox_toggled(bool checked)
{
    emit _fullScreenCheckBox_toggled(checked);
}

//垂直翻转
void ConfigurationWidget::on_verticalCheckBox_toggled(bool checked)
{
    emit _verticalCheckBox_toggled(checked);
}

void ConfigurationWidget::on_horizontalCheckBox_toggled(bool checked)
{
    emit _horizontalCheckBox_toggle(checked);
}

void ConfigurationWidget::on_grayCheckBox_toggled(bool checked)
{
    emit _grayCheckBox_toggled(checked);
}

void ConfigurationWidget::on_denoiseCheckBox_toggled(bool checked)
{
    emit _denoiseCheckBox_toggled(checked);
}
