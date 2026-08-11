#pragma once

#include "Disk.h"
#include "Layout.h"

struct SuperBlockData
{
    int totalBlocks;    //总块数
    int freeBlocks;    //空闲块数

    int totalInodes;    //总inode数
    int freeInodes;     //空闲inode数

    int bitmapStart;    //bitmap开始块
    int inodeStart;     //inode开始块
    int dataStart;      //数据区开始块
};

class SuperBlock
{
private:
    Disk *disk;
    SuperBlockData data;

public:
    SuperBlock(Disk* disk);

    bool format();  //格式化
    bool save();    //保存到磁盘
    bool load();    //从磁盘读取

    int getTotalBlocks() const { return data.totalBlocks; }
};
