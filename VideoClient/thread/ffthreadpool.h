#ifndef FFThreadPool_H
#define FFThreadPool_H

#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include<atomic>
/**
 * @class FFThreadPool
 * @brief 轻量级线程池实现类
 * @details 该类提供了固定数量的工作线程，用于异步执行提交的任务；
 *          支持提交普通函数、类成员函数（自动管理对象生命周期），支持带参数的成员函数调用；
 *          线程池采用生产者-消费者模型，通过互斥锁+条件变量实现任务队列的线程安全访问。
 *
 * @note 1. 成员函数提交时，传入的对象指针会被线程池自动 delete，无需外部手动释放；
 *       2. 线程池使用完毕后需调用 stop() + wait() 确保线程安全退出；
 *       3. 不支持动态调整线程数量，线程数在 init() 时确定。
 */
class FFThreadPool {
public:
    explicit FFThreadPool();
    ~FFThreadPool();

    void init(size_t threadCount_);
    void stop();
    void wait();


    /**
     * @brief 提交无参数的普通函数/可调用对象到线程池
     * @tparam Func 可调用对象类型（函数、lambda、bind 等）
     * @param func 待执行的可调用对象，要求无返回值、无参数
     * @example
     * ```cpp
     * pool.submit([](){ std::cout << "task execute" << std::endl; });
     * ```
     */
    template<typename Func>
    void submit(Func func){
        //把传入的 func（任意可调用对象）转换成标准的 std::function<void()> 类型，确保能被线程池的任务队列存储和执行
        std::function<void()> task = func;
        //enqueueTask(func);
        enqueueTask(task);
    }

    /**
     * @brief 提交无参数的类成员函数到线程池（自动释放对象）把一个 类的成员函数 提交给线程池执行，执行完自动把对象删掉！
     * @tparam Class 类类型
     * @tparam Func 类成员函数类型（无参数、无返回值）
     * @param obj 类对象指针，线程池执行完任务后会自动 delete 该对象
     * @param memberFunc 类成员函数指针，格式为 &Class::FuncName
     * @note 对象由线程池接管生命周期，外部不可再释放
     * @example
     * ```cpp
     * class Test { public: void run() {} };
     * pool.submit(new Test(), &Test::run);
     * ```
     */
    template<typename Class,typename Func>
    void submit(Class* obj,Func memberFunc){
        std::function<void()> task = [obj,memberFunc](){
            (obj->*memberFunc)(); // 执行成员函数
            delete obj;  // 执行完自动删除对象！
        };
        enqueueTask(task);
    }

    /**
     * @brief 提交带参数的类成员函数到线程池（自动释放对象）
     * @tparam Class 类类型
     * @tparam Func 类成员函数类型
     * @tparam Args 成员函数参数类型包
     * @param obj 类对象指针，线程池执行完任务后会自动 delete 该对象
     * @param memberFunc 类成员函数指针，格式为 &Class::FuncName
     * @param args 成员函数的参数（支持右值引用、左值引用）
     * @note 1. 参数会被完美转发到成员函数；
     *       2. 对象由线程池接管生命周期，外部不可再释放；
     *       3. 支持任意数量、任意类型的参数（需与成员函数签名匹配）
     * @example
     * ```cpp
     * class Test { public: void run(int a, std::string b) {} };
     * pool.submit(new Test(), &Test::run, 10, "hello");
     * ```
     */
    template<typename Class,typename Func,typename... Args>
    void submit(Class*obj,Func memberFunc, Args&&... args){
        std::function<void()> task =  [obj, memberFunc, args...]() mutable {
            (obj->*memberFunc)(std::forward<Args>(args)...);
            delete obj;
        };
        enqueueTask(task);
    }

private:
    //工作线程的核心循环函数
    void work();

    //从任务队列中获取一个任务
    std::function<void()> getTask();

    //将任务入队并唤醒一个等待的工作线程
    void enqueueTask(std::function<void()>task);

private:
    std::vector<std::thread> threadVec;      // 工作线程容器，存储所有启动的工作线程
    std::queue<std::function<void()>> taskQueue;  // 任务队列，存储待执行的任务
    std::mutex mutex;                        // 互斥锁，保护任务队列和线程池状态的线程安全
    std::condition_variable cond;            // 条件变量，用于线程间的任务通知和等待
    std::atomic<bool>m_stop;                 // 线程池停止标志（原子变量），避免多线程竞争
    size_t threadCount;                      // 工作线程数量，init() 时初始化

};
#endif // FFFFThreadPool_H
