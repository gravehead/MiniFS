#include "BufferCache.h"

#include <cstring>
#include <iostream>

BufferCache::BufferCache(Disk* disk)
{
    this->disk = disk;
    clock = 0;
    hitCount = 0;
    missCount = 0;
}

int BufferCache::findBlock(int blockID)
{
    for (int i = 0; i < CACHE_SIZE; i++)
    {
        if (cache[i].valid && cache[i].blockID == blockID)
            return i;
    }
    return -1;
}

int BufferCache::selectVictim()
{
    // 先找空闲槽位
    for (int i = 0; i < CACHE_SIZE; i++)
    {
        if (!cache[i].valid)
            return i;
    }

    // LRU: 找 lastAccess 最小的
    int victim = 0;
    for (int i = 1; i < CACHE_SIZE; i++)
    {
        if (cache[i].lastAccess < cache[victim].lastAccess)
            victim = i;
    }
    return victim;
}

char* BufferCache::readBlock(int blockID)
{
    int index = findBlock(blockID);

    if (index != -1)
    {
        // cache hit
        hitCount++;
        clock++;
        cache[index].lastAccess = clock;
        return cache[index].data;
    }

    // cache miss
    missCount++;
    index = selectVictim();

    // 淘汰 dirty block 要先写回
    if (cache[index].valid && cache[index].dirty)
    {
        disk->writeBlock(cache[index].blockID, cache[index].data);
    }

    // 从磁盘读取
    if (!disk->readBlock(blockID, cache[index].data))
        return nullptr;

    cache[index].blockID = blockID;
    cache[index].valid = true;
    cache[index].dirty = false;
    clock++;
    cache[index].lastAccess = clock;

    return cache[index].data;
}

bool BufferCache::writeBlock(int blockID, const char* data)
{
    int index = findBlock(blockID);

    if (index == -1)
    {
        index = selectVictim();

        if (cache[index].valid && cache[index].dirty)
        {
            disk->writeBlock(cache[index].blockID, cache[index].data);
        }

        cache[index].blockID = blockID;
        cache[index].valid = true;
    }

    memcpy(cache[index].data, data, Disk::BLOCK_SIZE);
    cache[index].dirty = true;
    clock++;
    cache[index].lastAccess = clock;

    return true;
}

bool BufferCache::flush()
{
    for (int i = 0; i < CACHE_SIZE; i++)
    {
        if (cache[i].valid && cache[i].dirty)
        {
            if (!disk->writeBlock(cache[i].blockID, cache[i].data))
                return false;
            cache[i].dirty = false;
        }
    }
    return true;
}