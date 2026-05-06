#ifndef FFEVENTLOOP_H
#define FFEVENTLOOP_H

class FFEventQueue;
class FFThreadPool;

#include<thread>
#include<atomic>

class FFEventLoop {
public:
    explicit FFEventLoop();
    ~FFEventLoop();
    void init(FFEventQueue* evQueue_, FFThreadPool* threPool_);
    void start();
    void stop();
    void wait();
private:
    void work();

private:
    FFEventQueue* evQueue;    //< 事件队列指针，存储待处理的FFEvent事件
    FFThreadPool* threPool;   //< 线程池指针，用于异步执行事件的work()方法

    std::thread loopThread;   //< 事件循环的工作线程，独立运行work()方法
    std::atomic<bool> m_stop; //< 循环现场停止标志（原子变量），保证多线程读写安全

};


#endif // EVENT_LOOP_HPP
