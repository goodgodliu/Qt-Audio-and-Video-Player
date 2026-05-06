#ifndef FFAFRAMEQUEUE_H
#define FFAFRAMEQUEUE_H

#include <iostream>
#include <queue>
#include <condition_variable>
#include <mutex>
#include <atomic>

extern "C" {
#include <libavformat/avformat.h>
}

class FFAFrameQueue {
public:
    explicit FFAFrameQueue();
    ~FFAFrameQueue();

    void enqueue(AVFrame* srcFrame); //入队
    void enqueueNull();
    AVFrame* dequeue();

    void wakeAllThread();
    void clearQueue();

    void flushQueue();
    void close();
    void start();
private:
    AVFrame *peekQueue();
private:
    std::queue<AVFrame*> frmQueue;       // 数据队列
    std::mutex mutex;
    std::condition_variable cond;  // 条件变量：等待/唤醒
    std::atomic<bool> m_stop;  // 原子标记：是否停止
};

#endif // FFAFRAMEQUEUE_H
