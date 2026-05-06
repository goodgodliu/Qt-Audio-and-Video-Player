#include "ffplayerwindow.h"
#include "ui_ffplayerwindow.h"
#include"clientstylesheet.h"
#include"event/ffseekevent.h"
#include"thread/ffdemuxerthread.h"
#include"player/ffplayercontext.h"
#include"queue/ffeventqueue.h"
#include"render/ffarender.h"
#include"render/ffvrender.h"
#include"event/ffpauseevent.h"
#include"event/ffvolumeevent.h"
#include"event/ffstartevent.h"
#include"event/ffendevent.h"
#include"event/ffspeedevent.h"


FFPlayerWindow::FFPlayerWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FFPlayerWindow),
    videoListModel(new QStandardItemModel(this))
{
    ui->setupUi(this);
    ui->videoListView->setModel(videoListModel);
    ui->_toolFrame->hideConfigurationBtn();
    initPlayer();
}

void FFPlayerWindow::initStyle(){
    ui->processSlider->setStyleSheet(configurationStyle::sliderStyle);
    ui->timeLabel->setStyleSheet(configurationStyle::smallLabelStytle);
    ui->addVideoBtn->setStyleSheet(nativeWidgetStyle::addVideoStyle);
    ui->deleteVideoBtn->setStyleSheet(nativeWidgetStyle::deleteVideoStyle);
    ui->videoListLabel->setStyleSheet(nativeWidgetStyle::labelStytle);
    ui->onListTabel->setStyleSheet(nativeWidgetStyle::onListLabelStyle);
    ui->videoListView->setStyleSheet(nativeWidgetStyle::listViewStyle);
    ui->videoListFrame->setStyleSheet(nativeWidgetStyle::frameStytle);
}

void FFPlayerWindow::connectSignals()
{
    // 渲染区域（视频画面）
    connect(ui->glWidget,&FFGLRenderWidget::mouseDoubleClick,this,&FFPlayerWindow::fullScreen);
    connect(ui->glWidget,&FFGLRenderWidget::mouseClick,this,&FFPlayerWindow::sendPauseEvent);

    // 进度条
    connect(ui->processSlider,&clickedHorizontalSlider::videoSliderChange,this,&FFPlayerWindow::sendSeekEvent);

    // 工具栏按钮
    connect(ui->_toolFrame,&toolFrame::_pauseBtn_clicked,this,&FFPlayerWindow::sendPauseEvent);
    connect(ui->_toolFrame,&toolFrame::_volumeHorizontalSlider_valueChanged,this,&FFPlayerWindow::sendVolumeEvent);
    connect(ui->_toolFrame,&toolFrame::speedButtonClicked,this,&FFPlayerWindow::sendSpeedEvent);
    connect(ui->_toolFrame,&toolFrame::_nextBtn_clicked,this,&FFPlayerWindow::onNextBtn_clicked);
    connect(ui->_toolFrame,&toolFrame::_prevBtn_clicked,this,&FFPlayerWindow::onPrevBtn_clicked);

    connect(ui->_toolFrame,&toolFrame::fullScreenCheckBox_toggled,this,&FFPlayerWindow::onFullScreen);
    connect(ui->_toolFrame,&toolFrame::screenShotCheckBox_toggled,this,&FFPlayerWindow::screenShot);
}

//短暂禁用控件，防止快速重复点击
void FFPlayerWindow::changeUIState(QWidget* widget)
{
    //立刻禁用传入的控件（按钮、进度条等都不能点了）
    widget->setEnabled(false);

    //100毫秒 后，自动重新启用控件
    QTimer::singleShot(100,[widget](){
        widget->setEnabled(true);
    });
}
FFPlayerWindow::~FFPlayerWindow()
{

    if(playerCtx){
        delete playerCtx;
        playerCtx = nullptr;
    }
    delete ui;
}

// 点击截屏按钮时执行
void FFPlayerWindow::screenShot(bool checked)
{
    // 如果按钮是【取消状态】，直接返回，不做处理
    if(!checked) return;

    // 1. 标记：用户按下了截屏，等待渲染线程响应
    screenShotFlag = true;
    // 2. 截屏期间，禁止再次点击按钮（防止重复截屏）
    ui->_toolFrame->setScreenShotEnable(false);
    // 3. 启动一个 500ms（0.5秒）的计时器
    QTimer::singleShot(500,[this](){
        if(screenShotFlag){ //此时没有渲染图像
             ui->_toolFrame->setScreenShotText("截屏失败");
              // 清除标记
            screenShotFlag = false;
            // 取消按钮选中状态
            ui->_toolFrame->setScreenShotChecked(false);
            // 再等 0.5秒，恢复按钮文字和可点击状态
            QTimer::singleShot(500,[this](){
                 ui->_toolFrame->setScreenShotText("截屏");
                 ui->_toolFrame->setScreenShotEnable(true);
            });
        }
    });

}

void FFPlayerWindow::sendSpeedEvent(int index)
{
    // 定义支持的倍速列表：1倍、1.25倍、1.5倍、2倍、0.5倍
    static float speed[] = { 1.0f,1.25f,1.5f,2.0f,0.5f };
    FFEvent* speedEv = new FFSpeedEvent(playerCtx,speed[index]);
    evQueue->enqueue(speedEv);
    // 3. 更新界面UI显示当前倍速
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::init(FFPlayerContext *playerCtx_)
{
    playerCtx = playerCtx_; //浅拷贝
    evQueue = &FFEventQueue::getInstance(); //获取唯一的事件队列
}

// 保存截图：传入YUV图像数据，转换成图片并保存到文件夹
void FFPlayerWindow::saveScreenShot(uint8_t*yBuf,uint8_t*uBuf,uint8_t*vBuf,int width,int height){
    cv::Mat yuvImage(height + height / 2, width, CV_8UC1);
    memcpy(yuvImage.data, yBuf, width * height);
    memcpy(yuvImage.data + width * height, uBuf, width * height / 4);
    memcpy(yuvImage.data + width * height + width * height / 4, vBuf, width * height / 4);
    cv::Mat bgrImage;
    cv::cvtColor(yuvImage, bgrImage, cv::COLOR_YUV2BGR_I420);

    QDateTime currentDateTime = QDateTime::currentDateTime();
    QString currentTimeStr = currentDateTime.toString("yyyyMMddHHmmss");

    QDir dir;
    if(!dir.exists("../screenShot")){
        if (!dir.mkpath("../screenShot")) {
            std::cerr << "Failed to create screenShot Folder!"<<std::endl;
            return;
        }
    }

    cv::imwrite("../screenShot/" + currentTimeStr.toStdString() + ".jpg", bgrImage);
    ui->_toolFrame->setScreenShotText("截屏成功！");
    changeUIState(ui->_toolFrame);

    QTimer::singleShot(400,[this](){
         ui->_toolFrame->setScreenShotText("截屏");
        ui->_toolFrame->setScreenShotChecked(false);
        ui->_toolFrame->setScreenShotEnable(true);
    });
}

// 渲染一帧YUV视频画面到屏幕，在FFTimer::playVideo被调用
void FFPlayerWindow::renderYUV(uint8_t*yBuf,uint8_t*uBuf,uint8_t*vBuf,int width,int height)
{
    //    auto start = std::chrono::high_resolution_clock::now();
    ui->glWidget->setYUVData(yBuf, uBuf, vBuf, width,height); // 1. 把YUV数据交给OpenGL控件去显示（真正画到屏幕上）
    //    auto end = std::chrono::high_resolution_clock::now();
    //    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    //    std::cout << "Render duration: " << duration << "us" << std::endl;

    // 2. 如果当前需要截图，就保存这一帧画面
    if(screenShotFlag){
        saveScreenShot(yBuf,uBuf,vBuf,width,height);
        screenShotFlag = false;
    }

    delete[] yBuf;
    delete[] uBuf;
    delete[] vBuf;
}

// 更新播放器当前播放时间（秒），被void FFProcessEvent::work()调用
void FFPlayerWindow::showPlayerProcessSec(int curSec_)
{

    curSec = curSec_; // 1. 保存当前播放秒数
    // 2. 将总秒数 转换为 时:分:秒
    int hourCur = curSec / 3600;
    int minuteCur = (curSec % 3600) / 60;
    int secondCur = curSec % 60;

    // 3. 格式化字符串：00:00:00 / 00:00:00
    QString curTime = QString("%1:%2:%3 / %4:%5:%6")
            .arg(hourCur, 2, 10, QChar('0'))
            .arg(minuteCur, 2, 10, QChar('0'))
            .arg(secondCur, 2, 10, QChar('0'))
            .arg(totalH, 2, 10, QChar('0'))
            .arg(totalM, 2, 10, QChar('0'))
            .arg(totalS, 2, 10, QChar('0'));

    // 4. 把时间显示到界面标签上
    ui->timeLabel->setText(curTime);

    if(!sliderStop){ //5. 更新进度条（sliderStop 为 false 时才更新，防止拖动时抖动）
        ui->processSlider->setValue(curSec);
    }
}

// 初始化播放器总时长 和 画面比例
// totalSec_: 视频总秒数
// aspect: 视频宽高比
void FFPlayerWindow::initPlayerTotalSec(int totalSec_,float aspect)
{
    // 重点：音频、视频都初始化完成后（readyCount == 2），才执行初始化
    if(++readyCount == 2){
        totalSec = totalSec_;

        totalH = totalSec / 3600;
        totalM = (totalSec % 3600) / 60;
        totalS = totalSec % 60;

        QString totalTime = QString("%1:%2:%3 / %4:%5:%6")
                .arg(0, 2, 10, QChar('0'))
                .arg(0, 2, 10, QChar('0'))
                .arg(0, 2, 10, QChar('0'))
                .arg(totalH, 2, 10, QChar('0'))
                .arg(totalM, 2, 10, QChar('0'))
                .arg(totalS, 2, 10, QChar('0'));
        ui->timeLabel->setText(totalTime);
        ui->processSlider->setSliderRange(0,totalSec); // 4. 设置进度条范围：0 ~ 总秒数

        ui->_toolFrame->setPauseBtnStatus(false);  // 5. 重置播放按钮为【播放状态】
        ui->_toolFrame->setVolumeSliderValue(80);  // 6. 设置默认音量 80
        readyCount= 0; // 7. 重置计数器
        ui->_toolFrame->setSpeedIndex(0);  // 8. 播放速度重置为speedStr[0] 等于 1倍速
    }

    // 如果传入了有效宽高比，设置画面比例
    if(aspect != -1){
        setAspect(aspect);
    }
}

void FFPlayerWindow::initVolumeSlider(){
    // 调用_toolFrame中的方法，初始化音量条
    ui->_toolFrame->initVolumeSlider();
}
void FFPlayerWindow::sendVolumeEvent(int value){
    // 1. 把 0~100 的整数，转换成播放器底层需要的 0.0 ~ 1.0 的小数
    double volume = value * 1.0  / 100;
    FFEvent* volumeEv = new FFVolumeEvent(playerCtx,volume);
    // 3. 把事件放入队列，交给后台线程执行真正的音量修改
    evQueue->enqueue(volumeEv);
}

// 设置列表项的选中状态
// item: 要操作的列表项
// status: true=选中，false=取消选中
void FFPlayerWindow::setItemFocus(QStandardItem *item, bool status)
{
    // 1. 根据列表项，获取它在列表中的索引位置
    QModelIndex targetIndex = videoListModel->indexFromItem(item);
    // 2. 获取视频列表的选择模型（专门管理选中状态的工具）
    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    if(status){
        // 3. 如果 status 是 true → 选中这一项 → 界面变蓝高亮
        selectionModel->select(targetIndex, QItemSelectionModel::Select);
    }
    else{
        //取消选中 → 恢复正常颜色
        selectionModel->select(targetIndex, QItemSelectionModel::Deselect);
    }
}

// 禁用进度条自动刷新（防止拖动时进度条乱跳）
void FFPlayerWindow::banSlider()
{
    static QTimer timer;
    if(timer.isActive()){
        timer.stop();
    }
    timer.start(1000);
    sliderStop = true;

    // 5. 定时器超时后，自动解除禁止
    connect(&timer,&QTimer::timeout,this,[this](){ sliderStop = false; });
}



//打开文件按钮, 点击【添加视频】按钮：弹出文件选择框，选择视频并加入播放列表
void FFPlayerWindow::on_addVideoBtn_clicked() {
    // 1. 弹出系统文件选择框，让用户选择视频文件
    QString filePath = QFileDialog::getOpenFileName( this,"选择视频文件",QDir::homePath(), "视频文件 (*.mp4 *.avi *.mkv *.mov *.ts)");
    if (filePath.isEmpty()) {
        return;
    }

    //文件添加到List里面
    bool status = addNewVideoToList(filePath);

    //相同视频文件
    if(status){
    }
}

void FFPlayerWindow::onFullScreen(bool checked)
{
    if(checked){ //全屏
        showFullScreen();
        ui->_toolFrame->hide();
        ui->videoListFrame->hide();
        ui->processFrame_->hide();
    }
    else{ //恢复默认大小
        showNormal();
        ui->_toolFrame->show();
        ui->processFrame_->show();
        setCursor(Qt::ArrowCursor);

    }
    changeUIState(ui->_toolFrame);
}

void FFPlayerWindow::on_videoListBtn_clicked() {
    // 如果播放列表现在是【显示】状态
    if (ui->videoListFrame->isVisible()) {
        ui->videoListFrame->hide(); //就把它【隐藏】
    } else {
        // 如果播放列表现在是【隐藏】状态
        ui->videoListFrame->show(); // 就把它【显示】
    }
    changeUIState(ui->videoListFrame);
}
// 视频播放完毕
void FFPlayerWindow::onPlayerEnd()
{
    playerEnd = true;
}
// 设置视频画面宽高比（防止画面拉伸变形）
void FFPlayerWindow::setAspect(float aspect)
{
    ui->glWidget->setAspect(aspect);
}
// 设置黑屏（清空画面）
void FFPlayerWindow::setBlackScreen()
{
    ui->glWidget->setBlackScreen();
}

// 键盘按键事件：处理播放器所有快捷键
void FFPlayerWindow::keyPressEvent(QKeyEvent *event)
{
    int sliderValue;
    int volumeValue;
    // 判断按下了哪个键
    switch(event->key()){
    // 1. ESC 键：退出全屏
    case Qt::Key_Escape:
        ui->_toolFrame->setFullScreenChecked(false);
        break;
    // 2. F 键：进入全屏
    case Qt::Key_F:
       ui->_toolFrame->setFullScreenChecked(true);
        break;
    // 3. 空格键：暂停 / 播放
    case Qt::Key_Space:
        sendPauseEvent();
        break;
    // 4. 左箭头：后退 15 秒
    case Qt::Key_Left:
        sliderValue = std::max(0,ui->processSlider->value() - 15);
        ui->processSlider->setValue(sliderValue);
        sendSeekEvent(sliderValue);
        banSlider();
        break;
    // 5. 右箭头：前进 15 秒
    case Qt::Key_Right:
        sliderValue = std::min(totalSec,ui->processSlider->value() + 15);
        ui->processSlider->setValue(sliderValue);
        sendSeekEvent(sliderValue);
        banSlider();
        break;
    // 7. 下箭头：音量 -10
    case Qt::Key_Down:
        volumeValue = std::max(0,ui->_toolFrame->getVolumeSliderValue() - 10);
        sendVolumeEvent(volumeValue);
        ui->_toolFrame->setVolumeSliderValue(volumeValue);
        break;
    // 7. 上箭头：音量 +10
    case Qt::Key_Up:
        volumeValue = std::min(100,ui->_toolFrame->getVolumeSliderValue() + 10);
        sendVolumeEvent(volumeValue);
        ui->_toolFrame->setVolumeSliderValue(volumeValue);
        break;
    // 其他按键，交给父类处理
    default:
        QWidget::keyPressEvent(event);
        break;
    }
}

void FFPlayerWindow::adjustVideo(int offset)
{
    // 把当前播放的视频路径（std::string）转成 QString
    QString currentFilePath = QString::fromStdString(url);

    // 遍历Hash表，找到对应Item的索引
    QModelIndex currentIndex;
    for(auto it = itemHashTable.begin(); it != itemHashTable.end(); ++it){
        if(it.value() == currentFilePath){
            currentIndex = videoListModel->indexFromItem(it.key());
            break;
        }
    }

    // 当前索引是否有效，如果索引无效（没找到这一行），直接退出，不往下执行
    if(!currentIndex.isValid()) return;

    // 获取下一个索引
    QModelIndex nextIndex = videoListModel->index(currentIndex.row() + offset, currentIndex.column());

    // 下一个索引是否有效，如果新的索引无效（已经是第一个或最后一个视频），直接退出
    if(!nextIndex.isValid()) return;

    // 获得播放路径，通过行号 → 拿到这一行的 item
    QStandardItem* adjustedItem = videoListModel->itemFromIndex(nextIndex);
    //用刚才的 item 去 QHash 表里查
    QString nextFilePath = itemHashTable[adjustedItem];

    sendStartEvent(nextFilePath.toStdString());

    // 取消所有项的 focus
    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    selectionModel->clearSelection();

    // 设置切换后的项为 focus 状态
    setItemFocus(adjustedItem, true);
}
//下一集
void FFPlayerWindow::onNextBtn_clicked()
{
    adjustVideo(1);
}

//上一集
void FFPlayerWindow::onPrevBtn_clicked()
{
    adjustVideo(-1);

}

// 发送视频播放事件
void FFPlayerWindow::sendStartEvent(const std::string &url_)
{
    url = url_;   // 1. 保存当前播放的视频路径
    FFEvent* startEv = new FFStartEvent(playerCtx,url);   // 2. 创建一个“开始播放”事件
    evQueue->enqueue(startEv);  // 3. 将事件放入事件队列，播放器线程会取出执行
    // 4. 更新界面标签：显示“正在播放: 视频名.mp4”。section("/",-1)从路径里截取最后一段，也就是只取文件名！
    setOnListLabel(QString::fromStdString(url).section("/",-1));
}

void FFPlayerWindow::sendEndEvent()
{
    url.clear();
    FFEvent* endEv = new FFEndEvent(playerCtx);
    evQueue->enqueue(endEv);
}
// 鼠标移动事件（只要鼠标在窗口上动，就会触发）
void FFPlayerWindow::mouseMoveEvent(QMouseEvent *event)
{
    // 判断鼠标是否在【控制栏/按钮】上
    bool flag = checkOnFrame();
    if(flag){
        // 正常处理鼠标移动
        QWidget::mouseMoveEvent(event);
    }
    // 如果鼠标 在视频画面上
    else{
        // 触发：显示控件、重置隐藏计时器
        onMouseMoved();
        // 继续处理鼠标移动
        QWidget::mouseMoveEvent(event);
    }
}

void FFPlayerWindow::fullScreen()
{
    // 判断当前是否【不是】全屏状态
    if(!ui->_toolFrame->fullScreenChecked()){ //全屏
        showFullScreen();          // 窗口全屏显示
        ui->_toolFrame->hide();    // 隐藏底部工具栏
        ui->videoListFrame->hide(); // 隐藏右侧播放列表
        ui->processFrame_->hide(); // 隐藏进度条
        ui->_toolFrame->setFullScreenChecked(true); // 标记为全屏状态
    }
    else{ //恢复默认大小
        showNormal();            // 恢复普通窗口大小
        ui->_toolFrame->show();  // 显示工具栏
        ui->processFrame_->show(); // 显示进度条
        ui->_toolFrame->setFullScreenChecked(false); // 标记为非全屏
    }
    changeUIState(ui->_toolFrame); // 刷新界面控件状态（启用/禁用、样式更新）
}

// 发送跳转事件：让视频跳到 value 秒的位置
void FFPlayerWindow::sendSeekEvent(int value)
{
    // 如果视频已经播放结束，不允许跳转
    if(playerEnd){
        return;
    }
    // 更新当前时间记录
    curSec = value;

    // 1. 创建一个“跳转事件”
    FFEvent* seekEv = new FFSeekEvent(playerCtx, value);

    // 2. 把事件放入队列，底层解码线程会执行跳转
    evQueue->enqueue(seekEv);

    // 3. 立刻更新界面进度条位置
    ui->processSlider->setValue(value);

    // 4. 刷新界面样式
    changeUIState(ui->processSlider);
}

void FFPlayerWindow::sendPauseEvent()
{
    // 1. 创建一个“暂停/继续事件”
    FFEvent* pauseEv = new FFPauseEvent(playerCtx);

    // 2. 放入事件队列
    evQueue->enqueue(pauseEv);

    // 3. 切换界面按钮图标（播放 ↔ 暂停）
    changePauseUI();
}

void FFPlayerWindow::initPlayer()
{
    // 1. 设置窗口最小大小
    setMinimumSize(1200, 800);

    // 2. 设置焦点策略（让窗口能接收键盘按键）
    setFocusPolicy(Qt::StrongFocus);

    // 3. 开启鼠标追踪（不用按住鼠标，移动就能触发事件）
    setMouseTracking(true);

    // 4. 初始化界面样式（皮肤、颜色、图标）
    initStyle();

    // 5. 初始化音量滑块
    initVolumeSlider();

    // 6. 连接所有信号与槽（按钮点击、事件响应）
    connectSignals();
}

void FFPlayerWindow::changePauseUI()
{
    // 1. 切换暂停/播放按钮的图标和样式
    ui->_toolFrame->setPauseBtnStyle();

    // 2. 更新工具栏控件状态
    changeUIState(ui->_toolFrame);
    // 3. 更新视频渲染区域状态
    changeUIState(ui->glWidget);
}

// 添加一个新视频到播放列表
// filePath：视频文件完整路径
// 返回：true 添加成功，false 已存在/失败
bool FFPlayerWindow::addNewVideoToList(const QString& filePath)
{
    if(videoList.contains(filePath)){ //已存在
        return false;
    }

    QString fileName = filePath.section("/",-1);

    // 3. 创建列表项（显示在界面上的那一行）
    QStandardItem* item = new QStandardItem(fileName);
    item->setEditable(false); // 设置不可编辑（用户不能改名）

    videoList.push_back(filePath);
    itemHashTable.insert(item,filePath);

    //添加到模型
    videoListModel->appendRow(item);

    //一开始加进来的时候,，设置选择状态，如果是【第一个视频】，默认选中它
    if(videoList.size() == 1){
        setItemFocus(item,true);
    }

    return true; // 添加成功
}

/*
mouseMoveEvent调用。全屏看视频时：
鼠标一动 → 立刻显示控制栏
3 秒不动 → 自动隐藏控制栏
*/
void FFPlayerWindow::onMouseMoved()
{

    // 1. 如果计时器正在跑，先停掉
    if(fullScreenTimer.isActive()){
        fullScreenTimer.stop();
    }
    // 2. 重新启动 3 秒倒计时
    fullScreenTimer.start(3000);
    // 3. 立刻显示 工具栏、进度条等控件
    setFullScreenState(true);

    // 4. 3 秒倒计时结束后，执行这里
    connect(&fullScreenTimer,&QTimer::timeout,this,[this](){
        // 如果鼠标不在控件上（在视频画面上）
        if(!checkOnFrame()){
            // 隐藏控件
            setFullScreenState(false);
        }
    });
}

// 设置全屏状态下的界面显示
// flag = true  → 显示 进度条、工具栏、鼠标
// flag = false → 隐藏 进度条、工具栏、鼠标
void FFPlayerWindow::setFullScreenState(bool flag)
{
    if(ui->_toolFrame->fullScreenChecked()){
        ui->processFrame_->setVisible(flag);
        ui->_toolFrame->setVisible(flag);
//        ui->videoListView->setVisible(flag);

        // 3. 控制鼠标指针
        // flag = true  → 显示正常箭头
        // flag = false → 隐藏鼠标（黑屏光标）
        setCursor(flag? Qt::ArrowCursor:Qt::BlankCursor);
    }

}

// 判断：鼠标当前 是否 停留在【工具栏/进度条/播放列表】上
bool FFPlayerWindow::checkOnFrame()
{
    // 1. 判断鼠标是否在【底部工具栏】上
    QPoint pos = ui->_toolFrame->mapFromGlobal(QCursor::pos()); //把 “鼠标在屏幕上的位置” 转换成 “相对于工具栏左上角的位置”
    if (pos.x() >= 0 && pos.y() >= 0 && pos.x() < ui->_toolFrame->width() && pos.y() < ui->_toolFrame->height()) {
        return true;
    }
    // 2. 判断鼠标是否在【进度条】上
    pos = ui->processFrame_->mapFromGlobal(QCursor::pos());
    if (pos.x() >= 0 && pos.y() >= 0 && pos.x() < ui->processFrame_->width() && pos.y() < ui->processFrame_->height()) {
        return true;
    }
    // 3. 判断鼠标是否在【播放列表】上
    pos = ui->videoListView->mapFromGlobal(QCursor::pos());
    if (pos.x() >= 0 && pos.y() >= 0 && pos.x() < ui->videoListView->width() && pos.y() < ui->videoListView->height()) {
        return true;
    }

    return false;
}

void FFPlayerWindow::setOnListLabel(const QString &text)
{
    ui->onListTabel->setText("正在播放:" + text);
}

void FFPlayerWindow::on_videoListView_doubleClicked(const QModelIndex &index){
    // 1. 通过双击的位置(index)，拿到对应的列表项 item
    QStandardItem *item = videoListModel->itemFromIndex(index);
    // 2. 通过 item（Key），从哈希表中取出 视频完整路径（Value）
    QString selectedPath = itemHashTable[item];

    //    std::cerr<<"on_videoListView_doubleClicked"<<std::endl;
    // 3. 把Qt字符串转为C++标准字符串
    std::string url = selectedPath.toStdString();
    // 4. 发送“开始播放”事件，真正播放视频
    sendStartEvent(url);


}
void FFPlayerWindow::removeVideoFromList(QStandardItem* item)
{
    // 1. 安全检查：如果传入的item是空指针，直接返回
    if(item ==nullptr){
        qDebug()<<"itme不存在，为nullptr!";
        return;
    }

    //2. 从Hash表中取出这个item对应的视频文件路径
    QString filePath = itemHashTable[item];
    // 3. 从 videoList 链表中删除对应的视频路径
    for(auto it = videoList.begin();it!=videoList.end();it++){
        if(*it == filePath){
            videoList.erase(it);
            break;
        }
    }
    // 4. 从 itemHashTable 哈希表中删除这条映射关系
    for(auto it = itemHashTable.begin();it!=itemHashTable.end();it++){
        if(*it == filePath){
            itemHashTable.erase(it);
            break;
        }
    }

    // 5. 获取item在列表中的索引（第几行）
    QModelIndex index = videoListModel->indexFromItem(item);
    // 6. 如果索引有效，从数据模型中删除这一行（界面会自动刷新）
    if(index.isValid()){
        videoListModel->removeRow(index.row());
    }
    else{
        qWarning()<<"无法删除，Item无效！";
        return;
    }

}

// 点击【删除视频】按钮：删除播放列表中选中的视频
void FFPlayerWindow::on_deleteVideoBtn_clicked()
{
    // 1. 获取列表的选择模型（管理选中状态）
    QItemSelectionModel *selectionModel = ui->videoListView->selectionModel();
    // 2. 获取所有【被选中】的行索引
    QModelIndexList selectedIndexs = selectionModel->selectedIndexes();

    // 遍历每一个选中的视频
    for(const QModelIndex&index : selectedIndexs){
        // 3. 通过索引拿到列表项 item
        QStandardItem *item = videoListModel->itemFromIndex(index);
        // 4. 通过 item(Key) 拿到视频路径(Value)
        QString selecedPath = itemHashTable[item];

        // 5. 如果【正在播放的视频】就是要删除的这个
        if(url == selecedPath.toStdString()){
            setOnListLabel("无");
            sendEndEvent();
        }
        // 6. 调用函数，真正从三个容器中删除数据
        removeVideoFromList(item);
    }

}

