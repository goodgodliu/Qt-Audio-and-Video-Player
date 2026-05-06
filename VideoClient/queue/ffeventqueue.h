#ifndef FFEVENTQUEUE_H
#define FFEVENTQUEUE_H

#include<iostream>
#include<queue>
#include<condition_variable>
#include<mutex>
#include<atomic>

class FFEvent;

class FFEventQueue final {
public:
    static FFEventQueue& getInstance(); // 获取唯一实例

    //禁用拷贝构造 + 赋值重载 → 保证全世界只有一个队列对象
    FFEventQueue(const FFEventQueue&) = delete;
    FFEventQueue& operator=(const FFEventQueue&) = delete;

    void enqueue(FFEvent* event);   // 把事件放进队列
    FFEvent* dequeue(); // 从队列取出事件
    void clearQueue();  // 清空队列 + 释放事件内存
    void wakeAllThread(); // 唤醒所有等待的线程，用于退出

    ~FFEventQueue();

private:
    FFEventQueue() : m_stop(false) {}

    std::queue<FFEvent*> evQueue;
    std::condition_variable cond;
    std::mutex mutex;
    std::atomic<bool> m_stop;
    /*
    std::queue<FFEvent*> evQueue;   // 真正存事件的队列
    std::condition_variable cond;   // 条件变量：队空时线程休眠，有事件时唤醒
    std::mutex mutex;               // 互斥锁：多线程同时操作队列不崩溃
    std::atomic<bool> m_stop;       // 原子标记：是否停止队列（退出用）
    */
};

#endif // FFEVENTQUEUE_H
