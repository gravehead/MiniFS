#pragma once

#include "Disk.h"
#include "Inode.h"
#include "Layout.h"

class InodeTable
{
private:
    Disk * disk;
    Inode inodes[INODE_COUNT];
    static const int INODE_PER_BLOCK = Disk::BLOCK_SIZE / sizeof(Inode);
    static const int blockCount =
    (INODE_COUNT + INODE_PER_BLOCK - 1)
    / INODE_PER_BLOCK;

public:
    InodeTable(Disk* disk);

    bool format();
    bool save();
    bool load();
    int allocateInode();
    bool freeInode(int inodeID);

    Inode& getInode(int id)
    {
    return inodes[id];
    }
};