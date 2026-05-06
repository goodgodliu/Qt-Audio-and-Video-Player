#ifndef FFVOLUMEEVENT_H
#define FFVOLUMEEVENT_H

#include"ffevent.h"
// "音量调节"事件
class FFVolumeEvent : public FFEvent
{
public:
    FFVolumeEvent(FFPlayerContext* playerCtx,double volume_);

    virtual void work()override;

private:
    double volume;
};

#endif // FFVOLUMEEVENT_H
