#include"ffvdecoder.h"
#include"queue/ffvframequeue.h"
#include"resampler/ffvresampler.h"

FFVDecoder::FFVDecoder()
    :m_stop(false){

}

FFVDecoder::~FFVDecoder()
{
    close();
}

void FFVDecoder::init(AVStream *stream_,FFVFrameQueue* frmQueue_)
{
    stream = stream_;
    frmQueue = frmQueue_;

    AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if(codec == nullptr){
        std::cerr<<"找不到视频解码器"<<std::endl;
        return;
    }

    codecCtx = avcodec_alloc_context3(codec);
    if(codecCtx== nullptr){
        std::cerr<<"分配解码器上下文失败"<<std::endl;
        avcodec_free_context(&codecCtx);
        return;
    }
    //把 AVStream 里的【编码参数】，复制到解码器上下文 AVCodecContext 里，让解码器知道 “该怎么解码”。
    int ret = avcodec_parameters_to_context(codecCtx,stream->codecpar);
    if(ret < 0)
    {
        printError(ret);
        avcodec_free_context(&codecCtx);
        return;
    }

    //0x01 是 FFmpeg 定义的宏：FF_THREAD_FRAME 作用：让解码器使用多核 CPU，一帧一帧并行解码，加速视频播放！
    codecCtx->thread_type = 0x01;
    codecCtx->thread_count = av_cpu_count() >> 1;// 使用 CPU 核心数的一半线程

    ret = avcodec_open2(codecCtx,codec,nullptr);
    if(ret < 0)
    {
        printError(ret);
        avcodec_free_context(&codecCtx);
        return;
    }

}

void FFVDecoder::flushDecoder()
{
    //清空 FFmpeg 解码器内部缓存
    avcodec_flush_buffers(codecCtx);
}

int FFVDecoder::getTotalSec()
{
    //av_q2d = 把 FFmpeg 的分数（AVRational） 转换成 小数（double）
    // 计算：视频总时长 = 流的总时长点数 × 时间基（转成秒）
    return static_cast<int>(stream->duration * av_q2d(stream->time_base));
}

FFVideoPars* FFVDecoder::getVideoPars()
{
    return swsvPars;
}

void FFVDecoder::enqueueNull()
{
    frmQueue->enqueueNull();
}

void FFVDecoder::wakeAllThread()
{
    frmQueue->wakeAllThread();
}

void FFVDecoder::stop()
{
    m_stop = true;
}

void FFVDecoder::flushQueue()
{
    frmQueue->flushQueue();
}

void FFVDecoder::close()
{
    if(codecCtx){
        avcodec_free_context(&codecCtx);
    }
    if(vPars){
        delete vPars;
        vPars = nullptr;
    }
    if(resampler){
        delete resampler;
        resampler = nullptr;
    }
    if(swsvPars){
        delete swsvPars;
        swsvPars = nullptr;
    }
}

void FFVDecoder::initResampler()
{
    resampler->init(vPars,swsvPars);
}

/*
保存真实视频信息（宽、高、帧率、格式、时间基）
准备转换器参数，并强制目标格式为 YUV420P
*/
void FFVDecoder::initVideoPars(AVFrame *frame)
{
    vPars->timeBase = stream->time_base;
    vPars->pixFmtEnum = codecCtx->pix_fmt;
    vPars->frameRate = codecCtx->framerate;
    vPars->width = frame->width;
    vPars->height = frame->height;

    memcpy(swsvPars,vPars,sizeof(FFVideoPars));
    //将swsvPars的视频格式改为 AV_PIX_FMT_YUV420P
    swsvPars->pixFmtEnum = AV_PIX_FMT_YUV420P;
}

void FFVDecoder::decode(AVPacket *packet)
{

    int ret = avcodec_send_packet(codecCtx,packet);
    if(ret < 0 && ret != AVERROR(EAGAIN)){
        printError(ret);
        avcodec_free_context(&codecCtx);
        return;
    }

    AVFrame* frame = av_frame_alloc();
    while(ret >= 0){
        ret = avcodec_receive_frame(codecCtx,frame);

        if(ret < 0){
            if(ret == AVERROR_EOF){
                break;// 解码结束，退出循环
            }
            else if(ret == AVERROR(EAGAIN)){
                continue;//当前没数据了，跳出本次循环，等待下一次 send packet
            }
            else{
                printError(ret);
                av_frame_free(&frame);
                avcodec_free_context(&codecCtx);
                return;
            }
        }
        else{
            if(vPars == nullptr){
                vPars = new FFVideoPars();
                swsvPars = new FFVideoPars();

                initVideoPars(frame);
                if(vPars->pixFmtEnum != swsvPars->pixFmtEnum){
                    resampler = new FFVResampler();
                    initResampler();
                }
            }

            if(resampler){
                AVFrame* swsFrame = nullptr;
                resampler->resample(frame,&swsFrame);
                av_frame_unref(frame);
                /*
                如果播放器要停止，就把当前正在处理的视频帧释放掉，然后安全退出解码，不崩溃、不泄漏内存！
                */
                if(m_stop.load(std::memory_order_acquire)){
                    av_frame_unref(swsFrame);
                    av_frame_free(&swsFrame);
                    //因为播放器是可以重复使用的！暂停后，如果不重置为 false，下次你再播放时，解码器会直接退出，无法播放！
                    m_stop.store(false,std::memory_order_release);
                    break;
                }
                else{
                    //先克隆一份 → 把克隆体放进队列 → 原来的临时帧销毁
                    frmQueue->enqueue(av_frame_clone(swsFrame));
                    av_frame_free(&swsFrame);
                    av_frame_unref(swsFrame);
                }
            }
            else{
                //  不需要进视频重采样的情况，先检查是否收到【停止播放】信号
                if(m_stop.load(std::memory_order_acquire)){
                    av_frame_unref(frame);
                    m_stop.store(false,std::memory_order_release);
                    break;
                }
                else{
                    frmQueue->enqueue(av_frame_clone(frame));
                    av_frame_unref(frame);
                    //                    std::cerr<<"decoder eunqueue!"<<std::endl;
                }
            }
        }
    }
    av_frame_free(&frame);
}

void FFVDecoder::printError(int ret)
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
