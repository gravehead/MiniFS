#pragma once

#include "Disk.h"
#include "Layout.h"

class Bitmap
{
private:
    Disk *disk;
    char bitmap[Disk::BLOCK_SIZE];  // 一个磁盘块大小的位示图缓存

public:
    Bitmap(Disk *disk);

    bool format();
    bool save();
    bool load();

    int allocateBlock();
    bool freeBlock(int blockID);

    bool isUsed(int blockID);
    bool rebuild(const char* newBitmap);
};