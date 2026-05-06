#ifndef FFPACKET_H
#define FFPACKET_H

#endif // FFPACKET_H

extern "C"{
#include"libavformat/avformat.h"
}
// 3. 定义数据包的三种类型 普通的音视频数据 刷新包 → 告诉解码器：把缓存的数据全部吐出来 空包 → 代表数据读取结束（文件播完了）
enum type{ NORMAL, FLUSH, NULLP };
struct FFPacket
{
    AVPacket packet;
    size_t serial;
    uint8_t type; // 包类型 → 就是上面的 NORMAL/FLUSH/NULLP
};
