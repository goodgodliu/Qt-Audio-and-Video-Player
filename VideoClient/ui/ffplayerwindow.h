#ifndef FFPLAYERWINDOW_H
#define FFPLAYERWINDOW_H

#include <QWidget>
#include <iostream>
#include<QHash>
#include<QStandardItem>
#include<QFileDialog>
#include<QTimer>
#include<opencv2/opencv.hpp>
#include<QDateTime>
#include<QDir>


namespace Ui {
class FFPlayerWindow;
}

extern "C"{
#include"libavformat/avformat.h"
}
class FFGLRenderWidget;
class FFDemuxerThread;
class FFPlayerContext;
class FFARender;
class FFVRender;
class FFEventQueue;

class FFPlayerWindow : public QWidget
{
    Q_OBJECT

public:
    explicit FFPlayerWindow(QWidget *parent = nullptr);
    ~FFPlayerWindow();

    void init(FFPlayerContext* playerCtx_); //播放器初始化

public slots:
    void renderYUV(uint8_t *yBuf, uint8_t *uBuf, uint8_t *vBuf, int width, int height);
    void showPlayerProcessSec(int curSec_);
    void initPlayerTotalSec(int totalSec_,float aspect);
    void onPlayerEnd();
    void setAspect(float aspect);
    void setBlackScreen();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event)override;

private slots:
    void fullScreen();
    void sendSeekEvent(int value);
    void sendPauseEvent();
    void initPlayer();

    bool addNewVideoToList(const QString &filePath);
    void on_videoListBtn_clicked();
    void on_addVideoBtn_clicked();
    void sendVolumeEvent(int value);

    void onMouseMoved();

    void setFullScreenState(bool flag);
    bool checkOnFrame();
    void on_videoListView_doubleClicked(const QModelIndex &index);

    void onNextBtn_clicked();
    void onPrevBtn_clicked();
    void on_deleteVideoBtn_clicked();
    void saveScreenShot(uint8_t*yBuf,uint8_t*uBuf,uint8_t*vBuf,int width,int height);
    void sendSpeedEvent(int index);

    void onFullScreen(bool checked);
    void screenShot(bool checked);
private:
    void changePauseUI(); //换播放/暂停按钮UI显示
    void initStyle(); //初始化界面样式
    void connectSignals(); //连接信号与槽函数
    void changeUIState(QWidget* widget);
    void initVolumeSlider();
    void setItemFocus(QStandardItem *item,bool status); // 设置列表项的选中状态
    void banSlider();
    void setOnListLabel(const QString &text);
    void adjustVideo(int offset); //根据传入的偏移量 offset，自动切换到上一个或下一个视频，并更新播放列表高亮

    void sendStartEvent(const std::string& url_);
    void sendEndEvent();
    void removeVideoFromList(QStandardItem *item); // 从播放列表中删除指定的视频项
    bool screenShotFlag = false; // 截图标记：true-需要截图，false-不截图

private:
    // Qt自动生成的UI对象，管理界面控件
    Ui::FFPlayerWindow *ui;
    // 播放器上下文，保存核心配置与状态
    FFPlayerContext* playerCtx = nullptr;
    // 播放器事件队列，用于线程间事件传递
    FFEventQueue* evQueue;

    // 视频总时长（秒）
    int totalSec = 0;
    // 当前播放时长（秒）
    int curSec = 0;

    // 总时长-小时
    int totalH = -1;
    // 总时长-分钟
    int totalM = -1;
    // 总时长-秒
    int totalS = -1;

    // 播放器就绪计数
    int readyCount = 0;

    // 视频文件路径列表
    QList<QString> videoList;
    // 列表项与文件路径映射表
    QHash<QStandardItem*,QString>itemHashTable;
    // 播放列表数据模型
    QStandardItemModel* videoListModel;

    // 进度条禁用标记：true-禁止自动刷新
    bool sliderStop = false;

    // 全屏模式定时器（用于自动隐藏控件）
    QTimer fullScreenTimer;
    // 播放结束标记
    bool playerEnd = false;
    // 当前播放视频路径
    std::string url;


};

#endif // FFPLAYERWINDOW_H
