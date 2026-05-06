#include "ffreadyevent.h"

FFReadyEvent::FFReadyEvent(FFPlayerContext *playerCtx, int totalSec_,float aspect_)
    :FFEvent (playerCtx),totalSec(totalSec_),aspect(aspect_)
{

}

FFReadyEvent::~FFReadyEvent()
{

}

void FFReadyEvent::work()
{
    //通知 UI 窗口执行playerWindow的槽函数 initPlayerTotalSec 函数，参数int totalSec, float aspect
    QMetaObject::invokeMethod(playerCtx->playerWindow,"initPlayerTotalSec",Qt::QueuedConnection,Q_ARG(int,totalSec),Q_ARG(float,aspect));
}
