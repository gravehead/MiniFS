#include "InodeTable.h"

InodeTable::InodeTable(Disk* disk, BufferCache* cache)
{
    this->disk = disk;
    this->cache = cache;
}

bool InodeTable::format()
{
    for (int i = 0; i < INODE_COUNT; i++)
    {
        inodes[i].id = i;
        inodes[i].used = false;
        inodes[i].isDirectory = false;
        inodes[i].fileSize = 0;
        inodes[i].dataBlock = INVALID_BLOCK;
        inodes[i].parent = -1;
        inodes[i].permission = 0;
    }
    return save();
}

bool InodeTable::save()
{
    for (int i = 0; i < blockCount; i++)
    {
        int start = i * INODE_PER_BLOCK;
        int count = INODE_PER_BLOCK;
        if (start + count > INODE_COUNT)
            count = INODE_COUNT - start;

        char buffer[Disk::BLOCK_SIZE] = {0};
        memcpy(buffer, &inodes[start], sizeof(Inode) * count);

        if (!cache->writeBlock(i + INODE_START_BLOCK, buffer))
            return false;
    }
    return true;
}

bool InodeTable::load()
{
    for (int i = 0; i < blockCount; i++)
    {
        int start = i * INODE_PER_BLOCK;
        int count = INODE_PER_BLOCK;
        if (start + count > INODE_COUNT)
            count = INODE_COUNT - start;

        char* buffer = cache->readBlock(INODE_START_BLOCK + i);

        if (buffer == nullptr)
            return false;

        memcpy(&inodes[start], buffer, sizeof(Inode) * count);
    }

    return true;
}

int InodeTable::allocateInode()
{
    for(int i = 1; i < INODE_COUNT; i++)
    {
        if (!inodes[i].used)
        {
            inodes[i].used = true;

            save();

            return i;
        }
    }
    return -1;
}

bool InodeTable::freeInode(int inodeID)
{
    if (inodeID < 1 || inodeID >= INODE_COUNT)
    {
        return false;
    }

    if (!inodes[inodeID].used)
    {
        return false;
    }

    inodes[inodeID].used = false;
    inodes[inodeID].fileSize = 0;
    inodes[inodeID].dataBlock = INVALID_BLOCK;

    save();

    return true;
}