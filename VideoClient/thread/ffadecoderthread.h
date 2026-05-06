#ifndef FFDECODERTHREAD_H
#define FFDECODERTHREAD_H

#include"ffthread.h"
extern "C"
{
#include"libavformat/avformat.h"
}

class FFAPacketQueue;
class FFADecoder;
class FFPlayerContext;
/**
 * @brief 音频解码线程类
 * @details 继承自 FFThread 基类，专门负责音频数据包的解码调度，
 *          从音频数据包队列中读取数据包并交给音频解码器处理，
 *          处理过程中包含seek冲刷、解码结束事件发送等逻辑
 */
class FFADecoderThread : public FFThread
{
public:
    FFADecoderThread();
    virtual ~FFADecoderThread() override;

    void init(FFADecoder* aDecoder_,FFAPacketQueue* aPktQueue_);
    void wakeAllThread();
    void close();
protected:
    virtual void run() override;

private:
    void sendEndEvent();
private:
    FFAPacketQueue* aPktQueue = nullptr;
    FFADecoder* aDecoder = nullptr;
    FFPlayerContext* playerCtx = nullptr;
};

#endif // FFDECODERTHREAD_H
