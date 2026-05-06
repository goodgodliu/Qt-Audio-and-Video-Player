#include "ffprocessevent.h"
#include"player/ffplayercontext.h"


FFProcessEvent::FFProcessEvent(FFPlayerContext *playerCtx, int curSec_)
  :FFEvent (playerCtx),curSec(curSec_)
{

}

FFProcessEvent::~FFProcessEvent()
{

}

void FFProcessEvent::work()
{
    //这是 Qt 里专门用来【跨线程调用函数】的函数。作用：让一段代码跑在 Qt 主线程（UI 线程），保证安全更新界面。
    QMetaObject::invokeMethod(playerCtx->playerWindow,"showPlayerProcessSec",Qt::QueuedConnection,Q_ARG(int,curSec));
}
