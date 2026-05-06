#include "ffvresampler.h"
#include"decoder/ffvdecoder.h"

FFVResampler::FFVResampler()
{

}

FFVResampler::~FFVResampler()
{
    if(swsCtx){
        sws_freeContext(swsCtx);
    }
    if(srcPars){
        delete srcPars;
        srcPars = nullptr;
    }
    if(dstPars){
        delete dstPars;
        srcPars = nullptr;
    }
    if(vBuffer){
        av_freep(&vBuffer);
        vBuffer = nullptr;
    }

}

void FFVResampler::init(FFVideoPars *srcPars_, FFVideoPars *dstPars_)
{
    srcPars = new FFVideoPars();
    memcpy(srcPars,srcPars_,sizeof(FFVideoPars));

    dstPars = new FFVideoPars();
    memcpy(dstPars,dstPars_,sizeof(FFVideoPars));

    initSws();
}

void FFVResampler::resample(AVFrame *srcFrame, AVFrame **dstFrame)
{
    // 1. 创建一个【目标格式、目标大小】的空视频帧,srcFrame是传出参数
    *dstFrame = allocFrame(dstPars,srcFrame);
    if(dstFrame == nullptr){
        return;
    }

    // 输出图像参数，是在 sws_getContext 创建转换器时就已经设置好了！sws_getContext
    sws_scale(swsCtx,
              srcFrame->data,srcFrame->linesize,0,srcFrame->height,
              (*dstFrame)->data,(*dstFrame)->linesize);
}

AVFrame* FFVResampler::allocFrame(FFVideoPars* vPars,AVFrame* srcFrame)
{
    //把【原始视频帧】转换成【播放器能播放的目标帧】
    AVFrame* frame = av_frame_alloc();

    //计算：存储一帧指定 格式 / 宽 / 高 的视频图像，需要多大的内存缓冲区（字节数）。
    int bufSize = av_image_get_buffer_size(vPars->pixFmtEnum,vPars->width,vPars->height,1);
    if(bufSize > maxbufSize){
        maxbufSize = bufSize;
        if(vBuffer){
            av_freep(&vBuffer);
        }
        vBuffer = static_cast<uint8_t*>(av_mallocz(bufSize));
        if(!bufSize){
            av_frame_free(&frame);
            std::cerr << "malloc vBuffer error!" << std::endl;
            return nullptr;
        }

    }

    //把申请好的内存缓冲区（vBuffer），正确绑定到 AVFrame 的 data 和 linesize 数组里
    int ret = av_image_fill_arrays(frame->data,frame->linesize,vBuffer,
                                   vPars->pixFmtEnum,vPars->width,vPars->height,1);

    if(ret < 0){
        printError(ret);
        av_frame_free(&frame);
        return nullptr;
    }

    frame->width = vPars->width;
    frame->height = vPars->height;
    frame->format = vPars->pixFmtEnum;
    frame->pts = srcFrame->pts;

    return frame;
}

void FFVResampler::initSws()
{
    swsCtx = sws_getContext(srcPars->width,srcPars->height,srcPars->pixFmtEnum,
                            dstPars->width,dstPars->height,dstPars->pixFmtEnum
                            ,SWS_BILINEAR,nullptr,nullptr,nullptr);
    if(!swsCtx){
        std::cerr << "sws_getContext error!" << std::endl;
        return;
    }

}

void FFVResampler::printError(int ret)
{
    char errorBuffer[AV_ERROR_MAX_STRING_SIZE];
    int res = av_strerror(ret,errorBuffer,sizeof errorBuffer);
    if(res < 0){
        std::cerr << "Unknow Error!" << std::endl;
    }
    else{
        std::cerr << "Error:" << errorBuffer << std::endl;
    }
}
