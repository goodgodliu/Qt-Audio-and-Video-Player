#ifndef FFEndEvent_H
#define FFEndEvent_H

#include"ffevent.h"
/*
当视频播放完后，安全、有序、优雅地关闭播放器所有模块（线程、队列、渲染器），防止崩溃、卡死、内存泄漏。
*/
class FFEndEvent : public FFEvent
{
public:
    FFEndEvent(FFPlayerContext* playerCtx);
    virtual ~FFEndEvent() override;

    //重写父类纯虚函数
    virtual void work() override;

private:
    FFDemuxerThread* demuxerThread;
    FFVDecoderThread* vDecoderThread;
    FFADecoderThread* aDecoderThread;
    FFARender* aRender;
    FFVRender* vRender;
    FFDemuxer* demuxer;
    FFADecoder* aDecoder;
    FFVDecoder* vDecoder;
    FFAPacketQueue* aPktQueue;
    FFVPacketQueue* vPktQueue;
    FFAFrameQueue* aFrmQueue;
    FFVFrameQueue* vFrmQueue;
    FFPlayerWindow* playerWindow;
};

#endif // FFEndEvent_H
