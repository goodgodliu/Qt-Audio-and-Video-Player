#ifndef FFTIMER_H
#define FFTIMER_H

#include <functional>
#include <thread>
#include <chrono>
#include<iostream>
#include <atomic>
#include <condition_variable>
#include"decoder/ffvdecoder.h"
class FFVFrameQueue;
class FFPlayerWindow;
class FFPlayerContext;
class FFVRender;

class FFTimer {
public:
    FFTimer();
    ~FFTimer();

    void init(FFPlayerWindow*playerWindow_, FFVDecoder*vDecoder_, FFVFrameQueue* frmQueue_,FFVRender* vRender_);
    void start();//启动定时器工作线程
    void wait();//等待定时器线程执行完毕（线程join）
    void stop();//停止定时器，结束播放线程循环
    void seek();
    void pause();
    void close();
    void wakeAllThread();
    void setSpeed(float speed_);

private:
    void work();//定时器线程主循环：定时唤醒 -> 渲染一帧视频
    /**
     * @brief 拷贝AVFrame中的YUV数据到本地缓存
     * @param frame 解码后的视频帧
     */
    void copyYUV(AVFrame* frame);

    /**
     * @brief 音视频同步优化算法：根据音视频时差动态调整帧间隔
     * @param delay 音视频时间差
     * @param standardInterval 标准帧间隔
     * @return 调整后的帧间隔
     */
    int optimizeSync(int64_t delay, int64_t standardInterval);

    //设置定时器间隔（毫秒）,（浮点数毫秒）, （int64微秒）
    void setTimerInterval(std::chrono::milliseconds interval_);
    void setTimerInterval(double interval_);
    void setTimerInterval(int64_t interval_);

    void initVideo();//初始化视频参数：帧率、帧间隔、同步阈值
    void playVideo();//播放单帧视频：取帧->同步->拷贝数据->通知渲染
    void sendEndEvent();//发送播放结束事件
    void sendReadyEvent();//发送播放器准备就绪事件

private:
    // 定时器帧间隔（微秒），控制每帧播放的延迟时间
    std::chrono::microseconds interval;

    // 定时器工作线程
    std::thread timerTread;
    // 线程停止标记，true表示退出线程循环
    bool m_stop;

    // 视频帧队列：存放解码后的视频帧
    FFVFrameQueue* frmQueue = nullptr;
    // 视频解码器：获取视频流信息、解码帧
    FFVDecoder* vDecoder = nullptr;
    // 视频参数：宽高、帧率、时间基等信息
    FFVideoPars* vPars = nullptr;
    // 播放器窗口：负责视频画面显示
    FFPlayerWindow* playerWindow = nullptr;
    // 播放器上下文：全局状态管理
    FFPlayerContext* playerCtx = nullptr;
    // 视频渲染器：执行YUV渲染逻辑
    FFVRender* vRender = nullptr;

    // 标准帧间隔（微秒）= 1000000 / 视频帧率
    int64_t standardInterval;
    // 音视频同步最大允许误差阈值
    int64_t syncThreshold;
    // 视频总时长（秒）
    int totalSec = -1;

    // 定时器线程同步互斥锁
    std::mutex mutex;
    // 定时等待条件变量：控制帧间隔休眠
    std::condition_variable cond;
    // 暂停等待条件变量：暂停时阻塞线程
    std::condition_variable pauseCond;
    // 暂停操作互斥锁
    std::mutex pauseMutex;

    // 原子标记：是否需要seek（线程安全）
    std::atomic<bool>seekFlag;
    // 原子标记：是否暂停（线程安全）
    std::atomic<bool>pauseFlag;

    // YUV三个分量缓存，存储当前要渲染的帧数据
    uint8_t* yBuf = nullptr;
    uint8_t* uBuf = nullptr;
    uint8_t* vBuf = nullptr;

    // 原子标记：是否修改播放速度（线程安全）
    std::atomic<bool>speedFlag;
    // 播放速度 1.0为正常速度
    float speed;
    // 速度计算因子：用于同步算法中调整帧间隔
    float speedFactor;

};

#endif // FFTIMER_H
