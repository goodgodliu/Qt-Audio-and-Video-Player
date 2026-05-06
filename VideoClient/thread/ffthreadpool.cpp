#include"thread/ffthreadPool.h"
#include<iostream>
FFThreadPool::FFThreadPool()
    :m_stop(true)
{
}

FFThreadPool::~FFThreadPool()
{
    stop();
}

void FFThreadPool::init(size_t threadCount_)
{
    threadCount = threadCount_; //传入线程数量
    for (size_t i = 0; i < threadCount; ++i) {
        threadVec.emplace_back(std::thread(&FFThreadPool::work,this));
    }
}

void FFThreadPool::work()
{
    // 一直循环取任务 → 执行任务 → 直到线程池停止就退出。
    m_stop = false;
    while(!m_stop){
        std::function<void()>task = getTask();
        if(task == nullptr){
            return;
        }
        std::cerr<<"task!"<<std::endl;
        task();
    }
}

std::function<void()> FFThreadPool::getTask()
{
    std::unique_lock<std::mutex>lock(mutex);
    /*
    只有下面两种情况，线程才会醒过来：
    任务队列不为空（有任务可以拿了）
    线程池要停止了（m_stop = true）
    */
    cond.wait(lock, [this]() { return m_stop.load() || !taskQueue.empty(); });

    // 如果线程池要关闭，而且队列也空了 → 返回空任务，表示线程可以退出了。
    if(m_stop && taskQueue.empty()){
        return nullptr;
    }

    std::function<void()> task = taskQueue.front();
    taskQueue.pop();
    std::cerr<<"getTask"<<std::endl;
    return task;
}

void FFThreadPool::enqueueTask(std::function<void()>task)
{
    std::lock_guard<std::mutex>lock(mutex);
    taskQueue.push(task);
    cond.notify_one();
}

void FFThreadPool::stop(){
    m_stop.store(true);
    cond.notify_all();
}

void FFThreadPool::wait()
{
    //阻塞等待线程池里所有工作线程全部跑完、彻底退出，主线程才能继续往下走。
    std::lock_guard<std::mutex>lock(mutex);
    for(auto& thread : threadVec){
        if(thread.joinable()){
            thread.join();
        }
    }
}
