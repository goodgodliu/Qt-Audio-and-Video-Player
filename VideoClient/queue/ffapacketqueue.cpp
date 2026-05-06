#include "ffapacketqueue.h"
#include"ffpacket.h"

#define MAX_PACKET_SIZE 500

FFAPacketQueue::FFAPacketQueue()
    : serial(0),m_stop(false)
{
}

FFAPacketQueue::~FFAPacketQueue()
{
    close();
}

FFPacket* FFAPacketQueue::dequeue()
{
    std::unique_lock<std::mutex> lock(mutex);
    cond.wait(lock,[this]() { return !pktQueue.empty() || m_stop.load(); });
    if(m_stop.load()){
        return nullptr;
    }
    FFPacket* ffpkt = pktQueue.front();
    pktQueue.pop();
    cond.notify_one();
//    std::cout << "dequeue apacket! "<< std::endl;
    return ffpkt;
}

FFPacket *FFAPacketQueue::peekQueue()
{
    std::lock_guard<std::mutex>lock(mutex);
    return pktQueue.empty()? nullptr : pktQueue.front();
}

void FFAPacketQueue::enqueue(AVPacket *pkt)
{
    std::unique_lock<std::mutex> lock(mutex);
    cond.wait(lock,[this]() { return pktQueue.size() < MAX_PACKET_SIZE  || m_stop.load(); });
    if(m_stop.load()){
        std::cerr<<"m_stop load!"<<std::endl;
        av_packet_unref(pkt);
        return;
    }
    //static_cast C++ 静态类型转换，编译期就能检查、最常用、最安全的「常规强转」。
    //分配一块足够存放 1 个 FFPacket 对象的内存，并且把这块内存全部清零，然后转成 FFPacket 指针
    FFPacket* ffpkt = static_cast<FFPacket*>(av_mallocz(sizeof(FFPacket)));
    av_init_packet(&ffpkt->packet);
    av_packet_move_ref(&ffpkt->packet,pkt);
    ffpkt->serial = serial;
    ffpkt->type = NORMAL;

    pktQueue.push(ffpkt);
//    std::cout << "enqueue apacket: "<< pktQueue.size()<< std::endl;
    cond.notify_one();
}

/*
往音频包队列里插入一个【特殊刷新包 FLUSH】，
同时把播放序列号 +1，
用来告诉解码器：清空旧数据，准备接收新数据！
（这就是拖动进度条的核心操作）
*/
void FFAPacketQueue::enqueueFlush()
{

    std::unique_lock<std::mutex> lock(mutex);
    cond.wait(lock,[this]() { return pktQueue.size() < MAX_PACKET_SIZE || m_stop.load(); });

    if(m_stop){
        return;
    }

    FFPacket* ffpkt = static_cast<FFPacket*>(av_mallocz(sizeof(FFPacket)));
    av_init_packet(&ffpkt->packet);
    ffpkt->type = FLUSH;
    ffpkt->serial = this->serial++;
    pktQueue.push(ffpkt);
    cond.notify_one();
}

//入队一个空包
void FFAPacketQueue::enqueueNull()
{
    std::unique_lock<std::mutex> lock(mutex);
    cond.wait(lock,[this]() { return pktQueue.size() < MAX_PACKET_SIZE || m_stop.load(); });

    if(m_stop){
        return;
    }

    FFPacket* ffpkt = static_cast<FFPacket*>(av_mallocz(sizeof(FFPacket)));
    av_init_packet(&ffpkt->packet);
    ffpkt->type = NULLP;
    ffpkt->serial = this->serial;
    ffpkt->packet.data = nullptr;
    pktQueue.push(ffpkt);

    cond.notify_one();
}

/*
旧数据（5） → 旧数据（5） → FLUSH（5） → 新数据（6） → 新数据（6） 当前 this->serial=6
将this->serial不为6的数据全部出队列
*/
void FFAPacketQueue::flushQueue()
{
    while(1){
        FFPacket* pkt = peekQueue();
        if(pkt == nullptr || pkt->serial == this->serial){
            break;
        }
        else{
            std::lock_guard<std::mutex>lock(mutex);
            pktQueue.pop();

            av_packet_unref(&pkt->packet);
            //释放FFPacket，av_freep作用：释放 av_malloc / av_mallocz 分配的内存，并把指针置空（nullptr）。
            av_freep(&pkt);
        }
    }
    cond.notify_one();
}

size_t FFAPacketQueue::getSerial()
{
    return serial.load();
}

void FFAPacketQueue::clearQueue()
{
    std::lock_guard<std::mutex>lock(mutex);
    while(!pktQueue.empty()){
        FFPacket* ffpkt = pktQueue.front();
        pktQueue.pop();
        if(ffpkt!=nullptr){
            av_packet_unref(&ffpkt->packet);
            av_freep(&ffpkt);
        }
    }
}

void FFAPacketQueue::wakeAllThread()
{
    m_stop = true;
    cond.notify_all();
}

void FFAPacketQueue::close()
{
    wakeAllThread();
    clearQueue();
}

void FFAPacketQueue::start()
{
    m_stop = false;
}

