#include "Bitmap.h"
#include <cstring>

Bitmap::Bitmap(Disk* disk, BufferCache* cache)
{
    this->disk = disk;
    this->cache = cache;
}

bool Bitmap::format()
{
    std::memset(bitmap, SUPER_BLOCK, sizeof(bitmap));
    for (int i = 0; i < DATA_START_BLOCK; i++)
    {
        int byteIndex = i / 8;
        int bitIndex = i % 8;
        bitmap[byteIndex] |= (1 << bitIndex);
    }
    return save();
}

bool Bitmap::save()
{
    return cache->writeBlock(BITMAP_BLOCK, bitmap);
}

bool Bitmap::load()
{
    char* buffer = cache->readBlock(BITMAP_BLOCK);
    if (buffer == nullptr)
        return false;
    memcpy(bitmap, buffer, Disk::BLOCK_SIZE);
    return true;
}

int Bitmap::allocateBlock()
{
    for (int i = DATA_START_BLOCK; i < Disk::BLOCK_COUNT; i++)
    {
        int byteIndex = i / 8;
        int bitIndex = i % 8;
        if((bitmap[byteIndex] & (1 << bitIndex)) == 0)
        {
            bitmap[byteIndex] |= (1 << bitIndex);
            if (!save())
            {
                return -1;
            }
            return i;
        }
    }
    return -1;
}

bool Bitmap::freeBlock(int blockID)
{
    if (blockID < DATA_START_BLOCK || blockID >= Disk::BLOCK_COUNT)
    {
    return false;
    }
    
    int byteIndex = blockID / 8;
    int bitIndex = blockID % 8;
    if ((bitmap[byteIndex] & (1 << bitIndex)) == 0)
    {
        return false;
    }
    bitmap[byteIndex] &= ~(1 << bitIndex);
    if (!save())
    {
        return false;
    }
    return true;
}

bool Bitmap::isUsed(int blockID)
{
    if(blockID < 0 || blockID >= Disk::BLOCK_COUNT)
        return false;

    int byteIndex = blockID / 8;
    int bitIndex = blockID % 8;

    return (bitmap[byteIndex] & (1 << bitIndex)) != 0;
}

bool Bitmap::rebuild(const char* newBitmap)
{
    if(newBitmap == nullptr)
        return false;
    memcpy(bitmap, newBitmap, Disk::BLOCK_SIZE);
    return save();
}