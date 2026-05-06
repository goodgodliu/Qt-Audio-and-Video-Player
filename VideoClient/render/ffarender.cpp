#include "ffarender.h"
#include"queue/ffaframequeue.h"
#include"globalclock.h"
#include"queue/ffeventqueue.h"
#include"event/ffreadyevent.h"
#include"ui/ffplayerwindow.h"
#include"player/ffplayercontext.h"
#include"event/ffendevent.h"
#include"event/ffprocessevent.h"
#include"sonic/sonic.h"

FFARender::FFARender()
    :readyFlag(false),seekFlag(false),pauseFlag(false),speedFlag(false),speed(1)
{

}

FFARender::~FFARender()
{
    stop();
    close();

    if(playerCtx){
        delete playerCtx;
        playerCtx = nullptr;
    }
    if(abufOut){
        av_freep(&abufOut);
        abufOut = nullptr;
    }
}

void FFARender::close(){
    maxBufSize = -1;
    if(aOutput){
        aOutput->deleteLater();
        aOutput = nullptr;
    }
    if(aPars){
        delete  aPars;
        aPars = nullptr;
    }
    if(abuf){
        av_freep(&abuf);
        abuf = nullptr;
    }
    if(sonicCtx){
        sonicDestroyStream(sonicCtx);
        sonicCtx = nullptr;
    }


    readyFlag = false;
    seekFlag = false;
    pauseFlag = false;
    speedFlag = false;
    speed = 1;
}

void FFARender::setSpeed(float speed_)
{
    speed = speed_;
    speedFlag.store(true,std::memory_order_release);
}

void FFARender::init(FFAFrameQueue *frmQueue_, FFADecoder *aDecoder_,FFPlayerWindow* playerWindow_)
{
    frmQueue = frmQueue_;
    aDecoder = aDecoder_;

    playerCtx = new FFPlayerContext();
    playerCtx->playerWindow = playerWindow_;// 上下文关联播放器UI窗口
    playerCtx->aRender = this; // 上下文关联【自己】（音频渲染器）
    playerCtx->aFrmQueue = frmQueue_;//  上下文关联音频帧队列
}

void FFARender::stop()
{
    m_stop = true;
    pauseFlag = false;
    pauseCond.notify_all();
}

void FFARender::pause()
{
    bool flag = pauseFlag.load(std::memory_order_acquire); // 1. 读取当前是不是【暂停状态】
    pauseFlag.store(!flag,std::memory_order_release); //2. 翻转状态：暂停 ↔ 播放
    // 3. 如果原来是暂停状态，现在要恢复播放 → 唤醒等待的线程
    if(flag) {
        pauseCond.notify_one();
    }
}

void FFARender::setVolume(double volume)
{
    // 先判断音频输出设备是否已经创建
    if(aOutput){
        aOutput->setVolume(volume);
    }

}

bool FFARender::peekReady()
{
    return readyFlag.load(std::memory_order_acquire);
}

void FFARender::wakeAllThread()
{
    pauseCond.notify_all();
}

//音频线程的主循环函数
void FFARender::run()
{
    while(!m_stop){
        AVFrame* frame = frmQueue->dequeue();
        if(frame == nullptr){ //如果取到空帧，意味着文件读完了
            m_stop = true;
            break;
        }
        if(aPars == nullptr){
            initAudio();//初始化声卡
        }
        //过滤无效帧（帧的数据区全为空）
        if(!frame->data[0] && !frame->data[1] && !frame->data[2]){
            av_frame_free(&frame);
            //            m_stop = true;
            //            sendEndEvent();
            //            break;
            continue;
        }

        if(pauseFlag.load(std::memory_order_acquire)){
            std::unique_lock<std::mutex>lock(mutex);
            pauseCond.wait(lock);// 线程休眠，等待唤醒
            pauseFlag.store(false,std::memory_order_release);
        }

        playAudio(frame);//播放这一帧音频（真正发声）

        //释放帧内存
        av_frame_unref(frame);
        av_frame_free(&frame);
    }

}


void FFARender::initAudio()
{
    initAudioPars();
    clockBase = aPars->sampleSize * aPars->nbChannels * aPars->sampleRate; //计算每秒钟播放的 PCM 数据大小，用于音视频同步。
    aFormat.setCodec("audio/pcm");            // 编码格式：原始PCM（解码后的声音数据）
    aFormat.setSampleRate(aPars->sampleRate); // 采样率（如44100、48000）
    aFormat.setChannelCount(aPars->nbChannels); // 声道数（1单声道/2立体声）
    aFormat.setSampleSize(16);                // 采样位深：16bit（最通用）
    aFormat.setSampleType(QAudioFormat::SignedInt); // 有符号整数
    aFormat.setByteOrder(QAudioFormat::LittleEndian); // 小端序（通用）

    //查看设备是否支持
    /*
    获取系统默认扬声器 / 耳机
    如果设备不支持我们设置的格式
    自动切换到最接近的支持格式
    保证声音一定能播出来。
    */
    deviceInfo = QAudioDeviceInfo::defaultOutputDevice();
    if(!deviceInfo.isFormatSupported(aFormat)){
        aFormat = deviceInfo.nearestFormat(aFormat);
    }

    aOutput = new QAudioOutput(aFormat);
    aOutput->setVolume(1); //设置最大音量

    aDevice = aOutput->start(); //启动声卡 → 返回一个 “可写入声音数据” 的管道 → 赋值给 aDevice

    //准备事件
    if(!readyFlag.load(std::memory_order_relaxed)){
        totalSec = aDecoder->getToalSec();  //从音频解码器里拿文件总时长

        /*
        创建一个FFReadyEvent（自定义就绪事件）
        携带参数：
        playerCtx：播放器上下文
        totalSec：总时长
        -1：音频类型标识（区别于视频）
        作用：告诉 UI：音频设备启动完成，可以开始播放了！
        */
        FFEvent* event = new FFReadyEvent(playerCtx,totalSec,-1);
        FFEventQueue::getInstance().enqueue(event); //把事件放入全局事件队列
        //        std::cout<<"audio ready!"<<std::endl;
        readyFlag.store(true,std::memory_order_release);
    }
}

void FFARender::initAudioPars()
{
    FFAudioPars* tmpPars = aDecoder->getAudioPars();
    if(tmpPars == nullptr){
        return;
    }
    aPars = new FFAudioPars(); //手动创建，手动释放
    memcpy(aPars,tmpPars,sizeof(FFAudioPars));
}

void FFARender::playAudio(AVFrame *frame)
{

    uint8_t* playBuffer = nullptr;

    //计算一帧音频需要多大内存
    int64_t bufSize = av_samples_get_buffer_size(
                nullptr,
                aPars->nbChannels,
                frame->nb_samples,
                aPars->aFormatEnum,
                1);

    //根据bufSize，动态分配缓冲区（防止不够用）
    if(bufSize > maxBufSize){
        maxBufSize = bufSize;
        if(abuf){
            av_freep(&abuf);
        }
        abuf = static_cast<uint8_t*>(av_mallocz(maxBufSize));
        if(!abuf){
            std::cerr << "malloc abuf!" <<std::endl;
            return;
        }
    }

    //把音频数据拷贝到缓冲区，音频格式是 AV_SAMPLE_FMT_S16（16 位，交错格式），只用到frame->data[0]
    memcpy(abuf,frame->data[0],bufSize);
    playBuffer = abuf;

    if(speedFlag.load(std::memory_order_acquire)){ //速率改变需要重新创建
        if(sonicCtx != nullptr){ //销毁旧的 sonic 引擎（防止内存泄漏）
            sonicDestroyStream(sonicCtx);
        }
        sonicCtx = sonicCreateStream(aPars->sampleRate,aPars->nbChannels);
        //设置速率
        sonicSetSpeed(sonicCtx,speed); // 设置播放速度
        sonicSetPitch(sonicCtx,1.0f); // 音调不变（关键！）
        sonicSetRate(sonicCtx,1.0f); // 采样率不变
        speedFlag.store(false,std::memory_order_acquire);
    }

    if(fabs(speed - 1) >= 0.1){ //当速度不是 1.0 倍（差 0.1 以上），进行变速
//        std::cerr<<"changeSpeed:"<<speed<<std::endl;
        //1. 计算这一帧有多少个采样点总字节数 ÷（声道数 × 每个采样的字节数）。
        //总字节数 ÷（声道数 × 每个采样的字节数）sonic 库需要用采样点数量，而不是字节数
        int actual_out_samples = bufSize /
                (aPars->nbChannels * av_get_bytes_per_sample(aPars->aFormatEnum));

        //把原始 PCM 音频数据写入 sonic 变速引擎
        int out_ret = sonicWriteShortToStream(sonicCtx,(int16_t*)abuf,actual_out_samples);
        int num_samples = sonicSamplesAvailable(sonicCtx); //查询 sonic 处理完后每帧的采样点数

        int out_size = num_samples * av_get_bytes_per_sample(aPars->aFormatEnum) * aPars->nbChannels;//查询 sonic 处理完后一帧的数据大小
        av_fast_malloc(&abufOut,&abufOutSize,out_size); //复用已经有的内存

        int sonic_samples;
        if(out_ret){
            sonic_samples = sonicReadShortFromStream(sonicCtx,(int16_t*)abufOut,num_samples);//从 sonic 引擎中读取变速完成的音频数据
            playBuffer = abufOut;
            bufSize = sonic_samples * av_get_bytes_per_sample(aPars->aFormatEnum) * aPars->nbChannels;//变速后的数据一帧大小
        }
    }

    //计算当前音频帧的真实播放时间（毫秒）
    int64_t globalTime = frame->pts * av_q2d(aPars->timeBase) * 1e3;
//    std::cerr<<"audio frame pts :"<<frame->pts<<std::endl;
    globalClock* gClock = globalClock::getInstance(); //获取全局单例时钟
    gClock->setClock(globalTime); //更新全局时钟（音视频同步核心)
    sendProcessEvent((globalTime+500) / 1000);

//    std::cerr<<"audio pts:" << globalTime <<std::endl;
    int bytesWrite = 0; //记录已经成功写入声卡多少数据
    while(bytesWrite < bufSize){
        int64_t bytes = aDevice->write((const char*)playBuffer + bytesWrite, // 从当前未写入的位置开始
                                       bufSize - bytesWrite); // 剩余多少字节
        //声卡缓冲区满了
        if(bytes <= 0){
            std::this_thread::sleep_for(std::chrono::microseconds(1000));//等待 1ms,继续重试
            continue;
        }
        bytesWrite += bytes; //记录已经写了多少
    }
}

void FFARender::sendEndEvent()
{
    //    std::cerr<<"arender: sendStopEvent"<<std::endl;
    FFEvent* stopEv = new FFEndEvent(playerCtx);
    FFEventQueue::getInstance().enqueue(stopEv);
}

void FFARender::sendProcessEvent(int curSeconds)
{
    // 如果当前秒数 == 上一次发送的秒数 → 直接返回，不做任何事
    if(curSeconds == lastSec){
        return;
    }
    lastSec = curSeconds;// 记录当前秒数，下一次用来对比
    // 创建一个“进度更新事件”
    FFEvent* processEv = new FFProcessEvent(playerCtx,curSeconds);
    // 把事件放进队列，让UI主线程去更新界面
    FFEventQueue::getInstance().enqueue(processEv);
}

