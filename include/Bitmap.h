#pragma once

#include "Disk.h"
#include "BufferCache.h"
#include "Layout.h"

class Bitmap
{
private:
    Disk* disk;
    BufferCache* cache;
    char bitmap[Disk::BLOCK_SIZE];  // 一个磁盘块大小的位示图缓存

public:
    Bitmap(Disk* disk, BufferCache* cache);

    bool format();
    bool save();
    bool load();

    int allocateBlock();
    bool freeBlock(int blockID);

    bool isUsed(int blockID);
    bool rebuild(const char* newBitmap);
};