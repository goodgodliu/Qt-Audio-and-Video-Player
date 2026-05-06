#include"queue/ffeventqueue.h"
#include"thread/ffthreadpool.h"
#include"ffeventloop.h"
#include"ffevent.h"

void FFEventLoop::start() {
    m_stop = false;
    loopThread = std::thread(&FFEventLoop::work,this);
}

void FFEventLoop::stop()
{
    m_stop = true;

}

void FFEventLoop::wait()
{
    if(loopThread.joinable()){
        loopThread.join();
    }
}


void FFEventLoop::work()
{
    while(!m_stop) {
        //从事件队列里取出一个事件，使用了多态
        FFEvent* event = evQueue->dequeue();
        if(event == nullptr){
            continue;
        }

        // 把任务提交给线程池,用第1个 submit —— 专门接收【lambda / 普通函数】
        threPool->submit([event]() mutable
        {
            //根据不同的子类对象，调用不同的work()函数
            event->work();
            std::cout<<"submit task"<<std::endl;
            delete event;
        });
    }
}



FFEventLoop::FFEventLoop()
    :m_stop(true)
{

}

FFEventLoop::~FFEventLoop()
{
    stop();
    if(evQueue){
        delete evQueue;
        evQueue = nullptr;
    }
    if(threPool){
        delete threPool;
        threPool = nullptr;
    }
}

void FFEventLoop::init(FFEventQueue *evQueue_, FFThreadPool *threPool_)
{
    evQueue = evQueue_;
    threPool = threPool_;
}
