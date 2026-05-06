#ifndef FFVDECODER_H
#define FFVDECODER_H

// 引入标准输入输出头文件，用于打印日志/错误信息
#include<iostream>
// 声明C语言链接，避免C++名称修饰导致的FFmpeg函数链接错误
extern "C"
{
// FFmpeg格式处理头文件，包含AVFormatContext、AVStream等结构体
#include<libavformat/avformat.h>
// FFmpeg编解码核心头文件，包含AVCodecContext、AVCodec等结构体
#include <libavcodec/avcodec.h>
// FFmpeg CPU相关工具头文件，用于获取CPU核心数
#include <libavutil/cpu.h>
}
// 原子操作头文件，用于线程安全的布尔变量
#include<atomic>

// 前向声明帧队列类，避免循环包含，仅用于声明指针/引用
class FFVFrameQueue;
// 前向声明重采样/格式转换类，功能同上
class FFVResampler;

/**
 * @brief 视频参数结构体
 * 存储视频的核心参数信息，用于传递和保存视频解码后的格式/尺寸/时间基准等信息
 */
struct FFVideoPars{
    int width;                 // 视频宽度（像素）
    int height;                // 视频高度（像素）
    AVRational frameRate;      // 帧率（AVRational为分数形式，如{25,1}表示25fps）
    AVPixelFormat pixFmtEnum;  // 像素格式枚举（如AV_PIX_FMT_YUV420P、AV_PIX_FMT_RGB24等）
    AVRational timeBase;       // 时间基准（视频流的时间单位，如{1,1000}表示毫秒）
};

/**
 * @brief FFmpeg视频解码器核心类
 * 封装FFmpeg的视频解码逻辑，包含解码器初始化、帧解码、资源释放、参数管理等功能
 * 禁止拷贝构造和赋值，保证资源唯一管理
 */
class FFVDecoder
{
public:
    /**
     * @brief 构造函数
     * 初始化原子停止标志位为false
     */
    explicit FFVDecoder();

    /**
     * @brief 禁用拷贝构造函数
     * 防止浅拷贝导致的资源重复释放/访问错误
     */
    FFVDecoder(const FFVDecoder&) = delete;

    /**
     * @brief 禁用赋值运算符
     * 同上，保证解码器对象资源唯一管理
     */
    FFVDecoder& operator=(const FFVDecoder&) = delete;

    /**
     * @brief 析构函数
     * 调用close()释放所有资源
     */
    ~FFVDecoder();

    /**
     * @brief 解码AVPacket数据包
     * 将输入的AVPacket（编码后的数据包）送入解码器，获取解码后的AVFrame
     * @param packet 待解码的AVPacket指针（由FFmpeg解封装模块输出）
     */
    void decode(AVPacket* packet);

    /**
     * @brief 初始化解码器
     * 初始化FFmpeg解码器上下文，关联视频流和帧队列
     * @param stream_ 视频流指针（来自AVFormatContext的streams数组）
     * @param frmQueue_ 解码后帧的存储队列指针，用于传递解码后的AVFrame
     */
    void init(AVStream *stream_,FFVFrameQueue *frmQueue_);

    /**
     * @brief 刷新解码器缓冲区
     * 清空解码器内部的缓存帧，用于seek、暂停等场景的帧同步
     */
    void flushDecoder();

    /**
     * @brief 获取视频总时长（秒）
     * 基于视频流的duration和time_base计算总时长
     * @return 视频总时长，单位：秒
     */
    int getTotalSec();

    /**
     * @brief 获取格式转换后的视频参数
     * 返回swsvPars指针，包含转换后（如YUV420P）的视频参数
     * @return FFVideoPars指针，指向格式转换后的参数结构体
     */
    FFVideoPars* getVideoPars();

    /**
     * @brief 向帧队列插入空帧
     * 用于标记解码结束/流结束，通知消费线程停止等待
     */
    void enqueueNull();

    /**
     * @brief 唤醒帧队列中所有等待的线程
     * 用于停止解码时，唤醒阻塞在帧队列的读线程
     */
    void wakeAllThread();

    /**
     * @brief 停止解码
     * 设置原子停止标志位为true，通知解码循环退出
     */
    void stop();

    /**
     * @brief 清空帧队列
     * 调用帧队列的flush方法，清空所有缓存的解码帧
     */
    void flushQueue();

    /**
     * @brief 释放所有资源
     * 释放解码器上下文、视频参数结构体、重采样器等资源
     */
    void close();

private:
    /**
     * @brief 初始化重采样器
     * 配置重采样器的输入/输出参数，用于像素格式/尺寸转换
     */
    void initResampler();

    /**
     * @brief 初始化视频参数
     * 基于解码后的AVFrame和流信息，填充vPars和swsvPars
     * @param frame 解码后的AVFrame指针，用于获取实际的宽高信息
     */
    void initVideoPars(AVFrame *frame);

    /**
     * @brief 打印FFmpeg错误信息
     * 将FFmpeg返回的错误码转换为可读字符串并输出
     * @param ret FFmpeg函数返回的错误码（<0表示错误）
     */
    void printError(int ret);

private:
    AVCodecContext* codecCtx = nullptr;  // 解码器上下文，FFmpeg解码核心结构体，管理解码状态/参数
    AVStream* stream = nullptr;          // 关联的视频流指针，用于获取流参数/时长等信息
    FFVFrameQueue* frmQueue;             // 解码后帧的队列指针，用于传递解码后的AVFrame给播放模块
    FFVideoPars* vPars = nullptr;        // 原始视频参数（解码后未转换的参数）
    FFVideoPars* swsvPars = nullptr;     // 格式转换后的视频参数（如统一转换为YUV420P）
    FFVResampler* resampler = nullptr;   // 视频重采样/格式转换对象，用于像素格式/尺寸转换

    std::atomic<bool>m_stop;             // 线程安全的停止标志位，控制解码循环退出
};

#endif