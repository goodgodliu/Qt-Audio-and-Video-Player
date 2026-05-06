#ifndef GLOBALCLOCK_H
#define GLOBALCLOCK_H

#include<mutex>
#include<chrono>
#include<atomic>
/**
 * @brief 全局时钟类（单例模式）
 * @details 该类用于管理播放器的全局时钟，包含两种时钟类型：
 *          1. 原子类型的整型时钟（毫秒级），用于播放器核心时序控制；
 *          2. 系统时间戳时钟，用于关联真实系统时间；
 *          整体为单例设计，确保全局时钟唯一。
 */

class globalClock
{


public:
    globalClock();
    //单例模式，获取单例实例（懒汉式）
    static globalClock *getInstance();

    int64_t getClock();
    void setClock(int64_t _clock);
    void initClock();
    void setSysemClock(std::chrono::system_clock::time_point clock);
    std::chrono::system_clock::time_point getSystemClock();

private:
    std::atomic<int64_t> clock; //ms
    std::mutex sysMutex;

    /**
     * @brief 系统时间戳时钟
     * @note 存储真实的系统时间点，用于关联播放器时钟与系统绝对时间；
     *       需配合sysMutex保证线程安全
     */
    std::chrono::system_clock::time_point sysClock;
};

#endif // GLOBALCLOCK_H
