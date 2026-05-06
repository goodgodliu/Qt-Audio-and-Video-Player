#ifndef FFREADYEVENT_H
#define FFREADYEVENT_H

#include"ffevent.h"
//播放器准备就绪事件，专门用来处理音视频解码准备完成后，通知 UI 界面更新初始化信息的逻辑。
class FFReadyEvent : public FFEvent
{
public:
    FFReadyEvent(FFPlayerContext* playerCtx,int totalSec_,float aspect_);
    virtual ~FFReadyEvent() override;

    virtual void work()override;

private:
    int totalSec;
    float aspect = 0;
};

#endif // FFREADYEVENT_H
