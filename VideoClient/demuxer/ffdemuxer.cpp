#include "ffdemuxer.h"
#include "queue/ffapacketqueue.h"
#include "queue/ffvpacketqueue.h"
#include <iostream>

// #define SEEK_OFFSET 100000
#define SEEK_OFFSET 1
FFDemuxer::FFDemuxer()
    :seekPts(0),seekFlag(false),demuxerEOF(false)
{}

FFDemuxer::~FFDemuxer() {
    close();
}


void FFDemuxer::init(const std::string &url_, FFAPacketQueue *aPktQueue_, FFVPacketQueue *vPktQueue_)
{
    url = url_;
    aPktQueue = aPktQueue_;
    vPktQueue = vPktQueue_;

    initDemuxer();
}



int FFDemuxer::demux()
{
    AVPacket* packet = av_packet_alloc();
    av_init_packet(packet);

    int ret = av_read_frame(fmtCtx,packet);

    if(ret < 0){
        if(ret == AVERROR_EOF){
            //当解复用读到文件末尾（EOF）时
            aPktQueue->enqueueNull();
            vPktQueue->enqueueNull();
            std::cout<<"AVERROR_EOF"<<std::endl;
            demuxerEOF.store(true,std::memory_order_release);
            return 1;
        }
        else{
            //出现报错
            printError(ret);
            avformat_close_input(&fmtCtx);
            av_packet_free(&packet);
            return -1;
        }
    }

    //需要执行seek
    if(seekFlag.load(std::memory_order_acquire)){
        av_packet_unref(packet);
        av_packet_free(&packet);

        // 计算跳转区间：往前、往后各偏移一点，方便找关键帧
        int64_t minPts = seekPts - SEEK_OFFSET * AV_TIME_BASE;
        int64_t maxPts = seekPts + SEEK_OFFSET * AV_TIME_BASE;
        //强制把区间限制在 0 ~ 视频总时长 之间（不能越界）
        minPts = FFMIN(FFMAX(minPts, 0), fmtCtx->duration);
        maxPts = FFMIN(maxPts, fmtCtx->duration);


        //        av_seek_frame(fmtCtx,aStream->index,seekPts,0);
        //        av_seek_frame(fmtCtx,vStream->index,seekPts,0);

        avformat_seek_file(fmtCtx,-1,minPts,seekPts,maxPts,0);
        vPktQueue->enqueueFlush();
        aPktQueue->enqueueFlush();

        seekFlag.store(false,std::memory_order_release);
        return 0;
    }

    if(packet->stream_index == aStream->index){
        aPktQueue->enqueue(packet);
    }
    else if(packet->stream_index == vStream->index){
        vPktQueue->enqueue(packet);
    }

    av_packet_free(&packet);

    return 0;
}

void FFDemuxer::seek(int64_t seekSec) {
    //是否播放到文件末尾（EOF）。如果已经播放到末尾，想重新 seek，先关闭之前的解复用，在重新打开文件
    if(demuxerEOF.load(std::memory_order_acquire)){
        close();
        init(url,aPktQueue,vPktQueue); //重新打开文件
        demuxerEOF.store(false,std::memory_order_release);
    }
    seekPts = seekSec * AV_TIME_BASE; //AV_TIME_BASE ffmpeg时间基
    seekFlag.store(true);
}

AVStream *FFDemuxer::getAStream()
{
    return aStream;
}

AVStream *FFDemuxer::getVStream()
{
    return vStream;
}

void FFDemuxer::wakeAllThread()
{
    vPktQueue->wakeAllThread();
    aPktQueue->wakeAllThread();
}

void FFDemuxer::close()
{
    if (fmtCtx) {
        avformat_close_input(&fmtCtx);
    }
}

void FFDemuxer::printError(int ret)
{
    char errorBuffer[AV_ERROR_MAX_STRING_SIZE];
    int res = av_strerror(ret,errorBuffer,sizeof errorBuffer);
    if(res < 0){
        std::cerr << "Unknow Error!"<<std::endl;
    }
    else{
        std::cerr<<"Error:"<<errorBuffer<<std::endl;
    }

}

void FFDemuxer::initDemuxer()
{
    avformat_network_init();

    int cores = av_cpu_count() >> 1;
    av_dict_set(&opts,"threads",std::to_string(cores).c_str(),0); //多线程解复用


    int ret = avformat_open_input(&fmtCtx,url.c_str(),nullptr,&opts); //打开音视频文件 / 流
    if(ret < 0){
        avformat_close_input(&fmtCtx);
        printError(ret);
        return;
    }

    ret = avformat_find_stream_info(fmtCtx,nullptr); //探测并填充出完整的音视频流信息
    if(ret < 0){
        avformat_close_input(&fmtCtx);
        printError(ret);
        return;
    }

    for(size_t i = 0;i< fmtCtx->nb_streams; ++i){
        AVStream* stream = fmtCtx->streams[i];
        AVCodecParameters*codecPar = stream->codecpar;

        if(codecPar->codec_type == AVMEDIA_TYPE_AUDIO){
            aStream = stream;
            aTimeBase = stream->time_base;
        }
        else if(codecPar->codec_type == AVMEDIA_TYPE_VIDEO){
            vStream = stream;
            vTimeBase = stream->time_base;
        }
    }
}


