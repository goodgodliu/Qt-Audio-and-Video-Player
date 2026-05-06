#ifndef FFARENDER_H
#define FFARENDER_H

#include"thread/ffthread.h"
#include"decoder/ffadecoder.h"
#include<atomic>
#include<QAudioOutput>
#include<QIODevice>
#include<condition_variable>

extern "C"
{
#include"libavformat/avformat.h"
#include"libavutil/samplefmt.h"
}

struct sonicStreamStruct;
class FFADecoder;
class FFAFrameQueue;
class FFPlayerWindow;
class FFPlayerContext;

/**
 * @brief FFARender 音频渲染核心类
 * 功能：从音频帧队列取出解码后的PCM帧，通过Qt QAudioOutput播放
 * 支持：暂停/继续、音量调节、倍速播放、进度同步、seek跳转
 */
class FFARender : public FFThread
{
public:
    FFARender();
    virtual ~FFARender() override;

    /**
     * @brief 初始化音频渲染器
     * @param frmQueue_ 音频帧队列（存放解码后的AVFrame）
     * @param aDecoder_ 音频解码器
     * @param playerWindow_ 播放器主窗口（用于UI交互/事件通知）
     */
    void init(FFAFrameQueue* frmQueue_,FFADecoder* aDecoder_,FFPlayerWindow* playerWindow_);
    void stop();
    void pause();
    bool peekReady();// 查看音频是否初始化完成（准备就绪）
    void wakeAllThread();
    void seek();
    void close();
    void setSpeed(float speed_);
    void setVolume(double volume);
protected:
    virtual void run() override;

private:
    // 初始化Qt音频输出设备（QAudioOutput）
    void initAudio();

    // 从解码器中拷贝重采样音频参数（采样率、声道数、格式等）
    void initAudioPars();

    /**
     * @brief 播放一帧音频
     * @param frame 解码后的音频帧AVFrame
     * 处理：倍速、音量、写入声卡、同步时钟
     */
    void playAudio(AVFrame* frame);
    // 发送播放结束事件到UI
    void sendEndEvent();
    /**
     * @brief 发送播放进度事件
     * @param curSeconds 当前播放秒数
     */
    void sendProcessEvent(int curSeconds);
private:
    // ====================== 外部依赖对象 ======================
    FFAFrameQueue* frmQueue = nullptr;     // 音频帧队列（生产者：解码线程，消费者：渲染线程）
    FFADecoder* aDecoder = nullptr;        // 音频解码器
    FFPlayerWindow* playerWindow = nullptr;// 播放器UI窗口

    // ====================== Qt音频播放核心对象 ======================
    QAudioOutput* aOutput = nullptr;       // Qt音频输出设备
    QAudioFormat aFormat;                  // 音频格式（采样率、位深、声道）
    QIODevice* aDevice;                    // 音频IO设备，写入PCM数据
    QAudioDeviceInfo deviceInfo;           // 音频设备信息

    // ====================== 音频参数与缓冲区 ======================
    FFAudioPars* aPars = nullptr;          // 音频参数结构体
    uint8_t* abuf = nullptr;               // 音频原始数据缓冲区
    int64_t maxBufSize = -1;               // 缓冲区最大大小

    // ====================== 播放进度与时钟 ======================
    int clockBase = 0;                     // 时钟基准，用于音视频同步
    std::atomic<bool>readyFlag;            // 音频初始化完成标志（原子变量）
    int totalSec = 0;                      // 音频总时长（秒）
    FFPlayerContext* playerCtx = nullptr;  // 播放器上下文（全局状态）
    int lastSec = -1;                      // 上一次更新的进度秒数（避免频繁刷新UI）

    // ====================== 播放控制（线程安全） ======================
    std::atomic<bool>seekFlag;             // seek跳转标志
    std::atomic<bool>pauseFlag;            // 暂停标志

    std::condition_variable pauseCond;     // 暂停条件变量
    std::mutex mutex;                      // 暂停互斥锁

    // ====================== 倍速播放（sonic库） ======================
    sonicStreamStruct *sonicCtx = nullptr; // sonic变速上下文
    std::atomic<bool>speedFlag;            // 倍速修改标志
    float speed;                           // 当前倍速

    // ====================== 倍速后输出缓冲区 ======================
    uint8_t* abufOut = nullptr;            // 变速后音频数据缓冲区
    unsigned int abufOutSize = 0;          // 当前输出数据大小
    unsigned int maxaBufOut = -1;          // 输出缓冲区最大容量

};

#endif // FFARender_H
