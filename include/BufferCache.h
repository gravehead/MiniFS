#pragma once

#include "Disk.h"

constexpr int CACHE_SIZE = 16;

struct CacheBlock
{
    int blockID;
    char data[Disk::BLOCK_SIZE];
    bool valid;
    bool dirty;
    int lastAccess;    // LRU 时间戳

    CacheBlock()
    {
        blockID = -1;
        valid = false;
        dirty = false;
        lastAccess = 0;
    }
};

class BufferCache
{
private:
    Disk* disk;
    CacheBlock cache[CACHE_SIZE];
    int clock;           // 全局时间戳（每次访问 +1）

    int hitCount;
    int missCount;

    int findBlock(int blockID);
    int selectVictim();

public:
    BufferCache(Disk* disk);

    char* readBlock(int blockID);
    bool writeBlock(int blockID, const char* data);
    bool flush();

    int getHitCount()  const { return hitCount; }
    int getMissCount() const { return missCount; }
};