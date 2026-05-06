#include"fftimer.h"
#include"queue/ffvframequeue.h"
#include"ui/ffplayerwindow.h"
#include"globalclock.h"
#include<QMetaObject>
#include<iomanip>
#include"event/ffreadyevent.h"
#include"queue/ffeventqueue.h"
#include"player/ffplayercontext.h"
#include"event/ffendevent.h"

#define NOSYNC_THRESHOLD 10000 //10000 ms，超过10s便不在同步
const double MIN_INTERVAL_FACTOR = 0.01;
const double MAX_INTERVAL_FACTOR = 2.0;

FFTimer::FFTimer()
    :m_stop(false),seekFlag(false),pauseFlag(false),speedFlag(false),speed(1.0f),speedFactor(1.0f)
{

}

void FFTimer::init(FFPlayerWindow*playerWindow_, FFVDecoder *vDecoder_, FFVFrameQueue *frmQueue_, FFVRender *vRender_)
{
    playerWindow = playerWindow_;
    vDecoder = vDecoder_;
    frmQueue = frmQueue_;
    vRender = vRender_;

    playerCtx = new FFPlayerContext();
    playerCtx->playerWindow = playerWindow_;
    playerCtx->vRender = vRender_;
    playerCtx->vFrmQueue = frmQueue_;

}


void FFTimer::start() {
    m_stop = false;
    setTimerInterval(1e5); //等待音频一会
    timerTread = std::thread(&FFTimer::work,this);
}

void FFTimer::wait()
{
    //检查播放线程是否还在运行
    if (timerTread.joinable()){
        timerTread.join(); //阻塞等待线程结束
        std::cerr<<"timer thread has joined!"<<std::endl;
    }

}

void FFTimer::stop() {
    m_stop = true;
    pauseFlag = false;
    cond.notify_all(); //唤醒正在等待队列帧的线程
    pauseCond.notify_all(); //唤醒正在暂停状态的线程
}

void FFTimer::seek()
{

    if(!seekFlag.load(std::memory_order_acquire))
    {
        seekFlag.store(true,std::memory_order_release);
    }
}

void FFTimer::pause()
{
    bool flag = pauseFlag.load(std::memory_order_acquire);
    pauseFlag.store(!flag,std::memory_order_release); //把状态反过来
    if(flag) {
        pauseCond.notify_one(); //如果之前是暂停状态，现在要恢复播放,唤醒正在睡觉的播放线程
    }
}

//把播放器的所有「状态开关」全部重置为默认值，为下一次播放做准备！
void FFTimer::close()
{
    seekFlag = false;
    pauseFlag = false;
    speedFlag = false;
    speed = 1.0f;
    speedFactor = 1.0f;
}

void FFTimer::wakeAllThread()
{
    pauseCond.notify_all();
    cond.notify_all();
}

void FFTimer::setSpeed(float speed_)
{
    speedFlag.store(true,std::memory_order_release);
    speed = speed_;
}

// 给视频帧间隔 interval 赋值，统一转成【微秒】保存
void FFTimer::setTimerInterval(std::chrono::milliseconds interval_)
{
    interval = interval_;
}

void FFTimer::setTimerInterval(double interval_)
{
    interval = std::chrono::microseconds(static_cast<int64_t>(interval_));
}

void FFTimer::setTimerInterval(int64_t interval_)
{
    this->interval = std::chrono::microseconds(interval_);
}

void FFARender::seek()
{
    if(!seekFlag.load(std::memory_order_acquire))
    {
        seekFlag.store(true,std::memory_order_release);
    }
}
void FFTimer::playVideo()
{
    //    std::cout<<"playVideo callBack run!" << std::endl;

    AVFrame* frame = frmQueue->dequeue();
    if (frame == nullptr){
        stop();
        return;
    }

    if(pauseFlag.load()){ // 如果现在时暂停状态，等待条件变量唤醒
        std::unique_lock<std::mutex>lock(pauseMutex);
        pauseCond.wait(lock);
        pauseFlag.store(false,std::memory_order_release);
    }

    //帧的数据区全为空的，直接释放，不渲染
    if(!frame->data[0] && !frame->data[1]&&!frame->data[2]){
        av_frame_free(&frame);
        //        stop();
        //        sendEndEvent();
        return;
    }

    //第一次播放 → 初始化视频参数
    if(vPars == nullptr){
        initVideo();
    }

    int width = frame->width;
    int height = frame->height;

    int64_t videoTime = 1000 * frame->pts * av_q2d(vPars->timeBase);
    int64_t audioClock = globalClock::getInstance()->getClock();
    int64_t delay = videoTime - audioClock; //单位都为 ms
//    std::cerr<<"video time:" << videoTime<<std::endl;
    //    std::cout<< "videoTime = " <<std::fixed<< std::setprecision(6) << videoTime << std::endl;
    //    std::cout<< "audioClock = " <<std::fixed<< std::setprecision(6) << audioClock << std::endl;
    //    std::cout<< "syncThreshold = " <<std::fixed<< std::setprecision(6) << syncThreshold << std::endl;
    std::cout<< "delay = " <<std::fixed<< std::setprecision(6) << delay << std::endl;

    if(speedFlag.load(std::memory_order_acquire)){
        speedFactor = speed;
        speedFlag.store(false,std::memory_order_release);
    }
    int ret = optimizeSync(delay,standardInterval* 1.0 / speedFactor);//音视频同步

    // optimizeSync返回1，代表丢弃此帧
    if(ret == -1){
        av_frame_unref(frame);
        av_frame_free(&frame);
        return;
    }
    copyYUV(frame);

    //    std::cerr<<"renderYUV"<<std::endl;
    QMetaObject::invokeMethod(
                playerWindow, "renderYUV",
                Qt::QueuedConnection,
                Q_ARG(uint8_t*,yBuf),
                Q_ARG(uint8_t*,uBuf),
                Q_ARG(uint8_t*,vBuf),
                Q_ARG(int,width),
                Q_ARG(int,height)
                );

    av_frame_unref(frame);
    av_frame_free(&frame);
}

int FFTimer::optimizeSync(int64_t delay, int64_t standardInterval) {
    if (std::abs(delay) > NOSYNC_THRESHOLD) {
        setTimerInterval(standardInterval);
    }
    else {
        double factor = 1.0;
        if (delay > 0) { //视频快了，应该放慢视频
            factor = std::min(1.0 + delay / syncThreshold, MAX_INTERVAL_FACTOR); //factor为大于1的数，最大为MAX_INTERVAL_FACTOR
        }
        else { //视频慢了，应该加快视频播放
            double negativeFactor = std::max(0.25 * speedFactor, 1.0 + delay / syncThreshold); // 保证最低加速限度，不会无限快，最小50%加速
            factor = std::max(MIN_INTERVAL_FACTOR, negativeFactor); // 防止间隔过小，factor为小于1的数，最小为MIN_INTERVAL_FACTOR
        }

        // 应用安全边界并设置间隔（增加防抖动滤波），保存上一次的间隔，用来做平滑滤波
        static double lastInterval = standardInterval;
        double newInterval = standardInterval * factor; // 计算调整后的新等待时间

        // 滑动平均滤波（减少高频波动），平滑滤波 / 防抖动，新间隔 = 80% 上次的值 + 20% 新的值
        newInterval = 0.8 * lastInterval + 0.2 * newInterval;

        setTimerInterval(newInterval); //设置视频帧间隔 interval
        lastInterval = newInterval; // 保存这次的间隔，下次平滑滤波用

        // 如果视频落后音频太多 → 开始丢帧
        if (delay < -syncThreshold * 2) {
            static size_t dropCount = 0;
            if (dropCount++ % 2 == 0) { //每隔一次执行一次，每 2 次里丢 1 次帧
                setTimerInterval(1LL); //把帧间隔设为 1 微秒
                return -1;
            }
        }
    }

    return 0;
}

void FFTimer::initVideo()
{
    vPars = new FFVideoPars();
    memcpy(vPars, vDecoder->getVideoPars(), sizeof(FFVideoPars)); //从解码器里复制swsvPars视频信息
    standardInterval = static_cast<int>(1e6 / av_q2d(vPars->frameRate)); //计算 1 帧画面要等待多少微秒，也就是【标准帧间隔】
    //25帧时，syncThreshold值为40 ms
    syncThreshold = 1000 / av_q2d(vPars->frameRate);

    //准备事件
    totalSec = vDecoder->getTotalSec(); //获取视频总时长
    //创建一个准备好事件，并放进事件队列
    FFEvent* event = new FFReadyEvent(playerCtx,totalSec,vPars->width *1.0f / vPars->height);
    FFEventQueue::getInstance().enqueue(event);

}

FFTimer::~FFTimer() {
    stop();
    close();
}

void FFTimer::work()
{
    std::unique_lock<std::mutex>lock(mutex);// 1. 给线程加锁，保证多线程安全
    // 2. 只要没停止，就一直循环
    while (!m_stop) {
        // 3. 等待一段时间（interval = 帧间隔），然后醒来
        // 比如interval = 40ms 一帧，就睡 40ms
        cond.wait_for(lock,interval);
        if(!m_stop){
            playVideo();// 4. 如果醒来后还没停止，就播放一帧
        }
    }
}

void FFTimer::copyYUV(AVFrame *frame)
{
    //申请三块内存，用来存 Y,U,V 三个颜色通道的数据
    yBuf = new uint8_t[frame->width * frame->height];
    uBuf = new uint8_t[frame->width * frame->height /4];
    vBuf = new uint8_t[frame->width * frame->height /4];
    //拷贝 Y 分量（亮度）到yBuf
    for (int i = 0; i < frame->height; i++) {
        memcpy(yBuf + i * frame->width ,
               frame->data[0] + i * frame->linesize[0],
                frame->width);
    }
    //拷贝 U、V 分量（颜色）。U 和 V 宽高都减半
    for (int i = 0; i < frame->height / 2; i++) {
        memcpy(uBuf + i * frame->width / 2,
               frame->data[1] + i * frame->linesize[1],
                frame->width / 2);
        memcpy(vBuf + i *  frame->width / 2,
               frame->data[2] + i * frame->linesize[2],
                frame->width / 2);
    }

}

void FFTimer::sendEndEvent()
{
    FFEvent* stopEv = new FFEndEvent(playerCtx);
    FFEventQueue::getInstance().enqueue(stopEv);
}


