#ifndef FFADECODER_H
#define FFADECODER_H

#include<iostream>
#include<atomic>
extern "C"
{
#include<libavformat/avformat.h>
#include<libavutil/samplefmt.h>
}

/**
 * @brief 音频参数结构体，封装音频流的核心参数
 * 用于存储原始解码参数、重采样后目标参数
 */
struct FFAudioPars{
    int sampleRate;          // 采样率（如44100、48000）
    int nbChannels;          // 声道数（如1=单声道、2=立体声）
    AVRational timeBase;     // 时间基（音频帧的时间单位，用于时间戳转换）
    enum AVSampleFormat aFormatEnum; // 采样格式（如AV_SAMPLE_FMT_FLTP、AV_SAMPLE_FMT_S16）
    int sampleSize;          // 单个采样点的字节数（由采样格式决定）
};

// 前向声明，减少头文件依赖
class FFAFrameQueue;   // 音频帧队列类，用于存储解码后的音频帧
class FFAResampler;    // 音频重采样类，用于格式/采样率/声道数转换

/**
 * @brief 基于FFmpeg的音频解码器核心类
 * 负责音频数据包解码、音频参数管理、重采样、解码帧投递到队列，以及解码器生命周期控制
 */
class FFADecoder
{
public:
    /**
     * @brief 构造函数
     * 初始化原子停止标记为false，确保解码线程可正常运行
     */
    explicit FFADecoder();

    /**
     * @brief 禁用拷贝构造
     * 解码器包含指针/上下文资源，拷贝会导致资源冲突、重复释放，故禁用
     */
    FFADecoder(const FFADecoder&) = delete;

    /**
     * @brief 禁用赋值重载
     * 原因同拷贝构造，避免资源管理异常
     */
    FFADecoder& operator=(const FFADecoder&) = delete;

    /**
     * @brief 析构函数
     * 调用close()释放所有资源，确保析构时无内存泄漏
     */
    ~FFADecoder();

    /**
     * @brief 核心解码函数：将音频数据包解码为音频帧
     * @param packet 输入的音频压缩数据包（来自解复用器的AVPacket）
     * 流程：1. 发送数据包到解码器 2. 循环接收解码后的音频帧 3. 初始化参数/重采样 4. 投递帧到队列
     */
    void decode(AVPacket* packet);

    /**
     * @brief 初始化解码器
     * @param stream_ 音频流（包含编码参数的AVStream）
     * @param frmQueue_ 解码后音频帧的存储队列
     * 流程：查找解码器 -> 分配解码器上下文 -> 拷贝编码参数 -> 打开解码器
     */
    void init(AVStream* stream_,FFAFrameQueue* frmQueue_);

    /**
     * @brief 清空解码器内部缓冲区
     * 用于播放器seek（跳转）时，重置解码器状态，避免旧帧残留导致的音频错乱
     */
    void flushDecoder();

    /**
     * @brief 获取重采样后的音频参数
     * @return 指向swraPars的指针，供音频渲染模块（如Qt Audio/ALSA）使用
     */
    FFAudioPars* getAudioPars();

    /**
     * @brief 计算音频流的总时长（秒）
     * @return 音频总时长（整数，四舍五入）
     * 基于AVStream的duration和time_base转换计算
     */
    int getToalSec();

    /**
     * @brief 唤醒帧队列中所有阻塞的线程
     * 代理调用FFAFrameQueue::wakeAllThread()，用于停止播放/seek时唤醒取帧线程
     */
    void wakeAllThread();

    /**
     * @brief 线程安全标记解码停止
     * 设置原子变量m_stop为true，让decode()循环检测到后退出解码流程
     */
    void stop();

    /**
     * @brief 向帧队列投递空帧
     * 代理调用FFAFrameQueue::enqueueNull()，空帧作为"播放结束"标记，通知渲染线程停止
     */
    void enqueueNull();

    /**
     * @brief 清空帧队列
     * 代理调用FFAFrameQueue::flushQueue()，配合seek/停止播放时清理未渲染的帧
     */
    void flushQueue();

    /**
     * @brief 释放所有解码器相关资源
     * 释放解码器上下文、音频参数对象、重采样器，避免内存泄漏
     */
    void close();

private:
    /**
     * @brief 打印FFmpeg错误信息
     * @param ret FFmpeg函数返回的错误码
     * 将错误码转换为可读字符串并输出，方便调试
     */
    void printError(int ret);

    /**
     * @brief 初始化音频参数（原始+目标）
     * @param frame 解码后的首帧音频帧（用于提取原始参数）
     * 1. 从AVFrame/AVStream提取原始参数存入aPars 2. 初始化目标参数swraPars（默认S16格式）
     */
    void initAudioPars(AVFrame* frame);

    /**
     * @brief 初始化重采样器
     * 调用FFAResampler::init()，传入原始/目标参数，初始化格式转换逻辑
     */
    void initResampler();

    /**
     * @brief 打印音频格式信息（调试用）
     * 输出原始/目标音频的采样格式、采样率、声道数、时间基，方便排查格式转换问题
     */
    void printFmt();

private:
    AVCodecContext* codecCtx = nullptr;  // FFmpeg解码器上下文，管理解码核心状态
    FFAFrameQueue* frmQueue = nullptr;   // 解码后音频帧的队列指针，解耦解码与渲染
    AVStream* stream = nullptr;          // 关联的音频流，用于获取时长、时间基等信息
    FFAudioPars* aPars = nullptr;        // 原始音频参数（解码后未重采样的参数）
    FFAudioPars* swraPars = nullptr;     // 重采样后目标音频参数（适配音频输出）
    FFAResampler* resampler = nullptr;   // 音频重采样器，处理格式/采样率/声道数转换
    std::atomic<bool>m_stop;             // 线程安全的停止标记，控制解码循环退出
};

#endif