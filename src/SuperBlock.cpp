#include "SuperBlock.h"
#include "InodeTable.h"

#include <cstring>

SuperBlock::SuperBlock(Disk *disk): disk(disk) {}

bool SuperBlock::format()
{
    //初始化超级块信息
    data.totalBlocks = Disk::BLOCK_COUNT;
    data.freeBlocks = Disk::BLOCK_COUNT - DATA_START_BLOCK;

    data.totalInodes = INODE_COUNT;
    data.freeInodes = INODE_COUNT;

    data.bitmapStart = BITMAP_BLOCK;
    data.inodeStart = INODE_START_BLOCK;
    data.dataStart = DATA_START_BLOCK;

    return save();
}

bool SuperBlock::save()
{
    char block[Disk::BLOCK_SIZE] = {0};
    //把结构体复制到块开头
    std::memcpy(block, &data, sizeof(data));

    //将超级快写入Block0
    return disk->writeBlock(SUPER_BLOCK, block);
}

bool SuperBlock::load()
{
    char block[Disk::BLOCK_SIZE];

    if (!disk->readBlock(SUPER_BLOCK, block))
    {
        return false;
    }

    std::memcpy(&data, block, sizeof(data));

    return true;
}