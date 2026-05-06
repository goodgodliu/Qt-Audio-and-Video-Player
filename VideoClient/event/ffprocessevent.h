#ifndef FFPROCESSEVENT_H
#define FFPROCESSEVENT_H

#include"ffevent.h"

class FFPlayerWindow;
/*
FFProcessEvent = 播放器【更新进度条】事件它的作用就是：把当前播放秒数，安全地更新到 UI 界面的进度条上。
*/
class FFProcessEvent : public FFEvent
{
public:
    FFProcessEvent(FFPlayerContext* playerCtx,int curSec_);
    virtual ~FFProcessEvent()override;

    virtual void work()override;

private:
    int curSec;
};

#endif // FFPROCESSEVENT_H
