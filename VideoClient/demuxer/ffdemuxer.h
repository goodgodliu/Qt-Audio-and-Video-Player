#ifndef FFDEMUXER_H
#define FFDEMUXER_H

#include<string>
#include<iostream>
#include<atomic>
extern "C" {
#include <libavformat/avformat.h>
#include<libavutil/cpu.h>
}

class FFVPacketQueue;
class FFAPacketQueue;

class FFDemuxer {
public:
    /*
    单参数构造函数，禁止隐式类型转换
    禁用赋值运算符，禁用赋值运算符：防止多线程下的资源竞争和重复释放
    */
    explicit FFDemuxer();
    FFDemuxer(const FFDemuxer&) = delete;
    FFDemuxer& operator=(const FFDemuxer&) = delete;
    ~FFDemuxer();

    void init(std::string const& url,FFAPacketQueue* aPktQueue_,FFVPacketQueue* vPktQueue_);
    int demux(); //执行解复用操作：读取音视频帧并分发到对应队列
    void seek(int64_t seekSec);
    AVStream* getAStream();
    AVStream* getVStream();
    void wakeAllThread();
    void close();

private:
    void printError(int ret);
    void initDemuxer();
private:
    std::string url;                // 音视频源地址（本地文件/网络流）
    AVFormatContext* fmtCtx = nullptr; // FFmpeg解封装核心上下文，管理输入流的所有信息
    AVDictionary* opts = nullptr;   // 解封装选项（如线程数配置）
    AVStream* aStream = nullptr;    // 音频流指针，指向fmtCtx中的音频流
    AVStream* vStream = nullptr;    // 视频流指针，指向fmtCtx中的视频流

    FFAPacketQueue* aPktQueue = nullptr; // 音频包队列指针，解封装后的音频包存入此队列
    FFVPacketQueue* vPktQueue = nullptr; // 视频包队列指针，解封装后的视频包存入此队列

    AVRational aTimeBase;           // 音频流时间基（用于时间戳转换）
    AVRational vTimeBase;           // 视频流时间基（用于时间戳转换）

    int64_t seekPts;                // seek目标时间戳（单位：AV_TIME_BASE，即微秒）
    std::atomic<bool>seekFlag;      // seek标记（原子变量）：是否需要执行seek操作
    std::atomic<bool> demuxerEOF;   // EOF标记（原子变量）：是否已读取到流末尾

};

#endif // FF_DEMUXER_H
