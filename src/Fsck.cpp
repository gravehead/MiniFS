#include "Fsck.h"

#include "Disk.h"
#include "Bitmap.h"
#include "InodeTable.h"
#include "Directory.h"
#include "Inode.h"
#include "FileIndex.h"
#include "Layout.h"

#include <iostream>
#include <vector>

Fsck::Fsck(Disk* disk, Bitmap* bitmap, InodeTable* inodeTable, Directory* directory)
{
    this->disk = disk;
    this->bitmap = bitmap;
    this->inodeTable = inodeTable;
    this->directory = directory;
}

bool Fsck::check()
{
    std::cout << "Checking filesystem..." << std::endl;

    bool result = true;

    if (!checkInode())
        result = false;

    if (!checkDirectory())
        result = false;

    if (!checkOrphanInode())
        result = false;

    if (!checkBitmap())
        result = false;

    if (result)
        std::cout << "[OK] filesystem clean" << std::endl;
    else
        std::cout << "[ERROR] filesystem inconsistent" << std::endl;

    return result;
}

bool Fsck::checkInode()
{
    bool result = true;
    std::vector<int> blockOwner(Disk::BLOCK_COUNT, -1);

    for (int i = 0; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);

        if (!inode.used)
            continue;

        // 检查 index block 范围
        if (inode.dataBlock < DATA_START_BLOCK ||
            inode.dataBlock >= Disk::BLOCK_COUNT)
        {
            std::cout << "ERROR: inode " << i
                      << " invalid index block " << inode.dataBlock << std::endl;
            result = false;
            continue;
        }

        // 检查 index block 是否重复
        if (blockOwner[inode.dataBlock] != -1)
        {
            std::cout << "ERROR: duplicate index block " << inode.dataBlock
                      << " (inode " << blockOwner[inode.dataBlock]
                      << " and inode " << i << ")" << std::endl;
            result = false;
        }
        else
        {
            blockOwner[inode.dataBlock] = i;
        }

        // 文件: 检查数据块
        if (!inode.isDirectory)
        {
            char buffer[Disk::BLOCK_SIZE] = {0};

            if (!disk->readBlock(inode.dataBlock, buffer))
            {
                result = false;
                continue;
            }

            FileIndex* index = reinterpret_cast<FileIndex*>(buffer);

            int count = (inode.fileSize + BLOCK_SIZE - 1) / BLOCK_SIZE;

            for (int j = 0; j < count; j++)
            {
                int block = index->blocks[j];

                // 检查范围
                if (block < DATA_START_BLOCK ||
                    block >= Disk::BLOCK_COUNT)
                {
                    std::cout << "ERROR: inode " << i
                              << " invalid data block " << block << std::endl;
                    result = false;
                    continue;
                }

                // 检查重复
                if (blockOwner[block] != -1)
                {
                    std::cout << "ERROR: duplicate data block " << block
                              << " (inode " << blockOwner[block]
                              << " and inode " << i << ")" << std::endl;
                    result = false;
                }
                else
                {
                    blockOwner[block] = i;
                }
            }
        }
    }

    if (result)
        std::cout << "[OK] inode table" << std::endl;

    return result;
}

bool Fsck::checkDirectory()
{
    bool result = true;

    for (int i = 0; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);
        if (!inode.used || !inode.isDirectory)
            continue;

        char buffer[Disk::BLOCK_SIZE] = {0};
        if (!disk->readBlock(inode.dataBlock, buffer))
        {
            result = false;
            continue;
        }

        DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

        for (int j = 0; j < Directory::DIRECTORYENTRY_NUM; j++)
        {
            if (entries[j].inodeID == -1)
                continue;

            int childID = entries[j].inodeID;

            // 检查目录项指向的 inode 是否存在且有效
            if (childID < 0 || childID >= INODE_COUNT ||
                !inodeTable->getInode(childID).used)
            {
                std::cout << "ERROR: directory entry "
                          << entries[j].name
                          << " points to invalid inode "
                          << childID << std::endl;
                result = false;
            }
        }
    }

    if (result)
        std::cout << "[OK] directory" << std::endl;

    return result;
}

bool Fsck::checkOrphanInode()
{
    bool result = true;
    std::vector<int> refCount(INODE_COUNT, 0);

    // 扫描所有目录，统计引用计数
    for (int i = 0; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);
        if (!inode.used || !inode.isDirectory)
            continue;

        char buffer[Disk::BLOCK_SIZE] = {0};
        if (!disk->readBlock(inode.dataBlock, buffer))
            continue;

        DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

        for (int j = 0; j < Directory::DIRECTORYENTRY_NUM; j++)
        {
            if (entries[j].inodeID == -1)
                continue;

            int id = entries[j].inodeID;
            if (id >= 0 && id < INODE_COUNT)
                refCount[id]++;
        }
    }

    // 找孤儿: used=true 且 refCount=0 （root 除外）
    for (int i = 1; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);
        if (!inode.used)
            continue;

        if (refCount[i] == 0)
        {
            std::cout << "WARNING: inode " << i << " is orphan" << std::endl;
            result = false;
        }
    }

    if (result)
        std::cout << "[OK] orphan check" << std::endl;

    return result;
}

bool Fsck::checkBitmap()
{
    bool result = true;

    std::vector<bool> realUsed(Disk::BLOCK_COUNT, false);

    // 系统区域
    realUsed[SUPER_BLOCK] = true;
    realUsed[BITMAP_BLOCK] = true;

    for (int i = 0; i < INODE_BLOCK_COUNT; i++)
        realUsed[INODE_START_BLOCK + i] = true;

    // 扫描 inode
    for (int i = 0; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);

        if (!inode.used)
            continue;

        if (inode.dataBlock < DATA_START_BLOCK ||
            inode.dataBlock >= Disk::BLOCK_COUNT)
            continue;

        realUsed[inode.dataBlock] = true;

        if (!inode.isDirectory)
        {
            char buffer[BLOCK_SIZE] = {0};

            if (!disk->readBlock(inode.dataBlock, buffer))
                continue;

            FileIndex* index = reinterpret_cast<FileIndex*>(buffer);

            int count = (inode.fileSize + BLOCK_SIZE - 1) / BLOCK_SIZE;

            for (int j = 0; j < count; j++)
            {
                if (index->blocks[j] != INVALID_BLOCK)
                    realUsed[index->blocks[j]] = true;
            }
        }
    }

    // 对比 bitmap
    for (int i = 0; i < Disk::BLOCK_COUNT; i++)
    {
        bool bitmapState = bitmap->isUsed(i);

        if (bitmapState != realUsed[i])
        {
            std::cout << "ERROR: bitmap mismatch block " << i << std::endl;
            result = false;
        }
    }

    if (result)
        std::cout << "[OK] bitmap" << std::endl;

    return result;
}

bool Fsck::repair()
{
    std::cout << "Repairing filesystem..." << std::endl;

    // 先恢复孤儿（可能创建 lost+found，会分配新块）
    if (!repairOrphanInode())
    {
        std::cout << "orphan repair failed" << std::endl;
        return false;
    }

    // 再重建 bitmap（包含孤儿恢复后的新块）
    if (!repairBitmap())
    {
        std::cout << "bitmap repair failed" << std::endl;
        return false;
    }

    std::cout << "Repair finished" << std::endl;
    return true;
}

bool Fsck::repairBitmap()
{
    std::vector<bool> used(Disk::BLOCK_COUNT, false);

    // 系统区域
    used[SUPER_BLOCK] = true;
    used[BITMAP_BLOCK] = true;

    for (int i = 0; i < INODE_BLOCK_COUNT; i++)
        used[INODE_START_BLOCK + i] = true;

    // 扫描 inode
    for (int i = 0; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);

        if (!inode.used)
            continue;

        if (inode.dataBlock >= 0 && inode.dataBlock < Disk::BLOCK_COUNT)
            used[inode.dataBlock] = true;

        if (!inode.isDirectory)
        {
            char buffer[BLOCK_SIZE] = {0};

            if (!disk->readBlock(inode.dataBlock, buffer))
                continue;

            FileIndex* index = reinterpret_cast<FileIndex*>(buffer);

            int count = (inode.fileSize + BLOCK_SIZE - 1) / BLOCK_SIZE;

            for (int j = 0; j < count; j++)
            {
                int block = index->blocks[j];
                if (block != INVALID_BLOCK &&
                    block >= 0 && block < Disk::BLOCK_COUNT)
                {
                    used[block] = true;
                }
            }
        }
    }

    // 生成新 bitmap
    char newBitmap[Disk::BLOCK_SIZE] = {0};

    for (int i = 0; i < Disk::BLOCK_COUNT; i++)
    {
        if (used[i])
        {
            int byte = i / 8;
            int bit = i % 8;
            newBitmap[byte] |= (1 << bit);
        }
    }

    return bitmap->rebuild(newBitmap);
}

int Fsck::findLostFound()
{
    Inode& root = inodeTable->getInode(0);
    return directory->findEntry(root.dataBlock, "lost+found");
}

int Fsck::createLostFound()
{
    int inodeID = inodeTable->allocateInode();
    if (inodeID == -1)
        return -1;

    int blockID = bitmap->allocateBlock();
    if (blockID == -1)
    {
        inodeTable->freeInode(inodeID);
        return -1;
    }

    Inode& inode = inodeTable->getInode(inodeID);
    inode.id = inodeID;
    inode.used = true;
    inode.isDirectory = true;
    inode.fileSize = 0;
    inode.dataBlock = blockID;
    inode.parent = 0;
    inode.permission = 755;

    if (!directory->formatDirectory(blockID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return -1;
    }

    Inode& root = inodeTable->getInode(0);

    if (!directory->addEntry(root.dataBlock, "lost+found", inodeID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return -1;
    }

    inodeTable->save();
    return inodeID;
}

bool Fsck::repairOrphanInode()
{
    std::vector<int> refCount(INODE_COUNT, 0);

    // 扫描所有目录引用
    for (int i = 0; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);
        if (!inode.used || !inode.isDirectory)
            continue;

        char buffer[BLOCK_SIZE] = {0};

        if (!disk->readBlock(inode.dataBlock, buffer))
            continue;

        DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

        for (int j = 0; j < Directory::DIRECTORYENTRY_NUM; j++)
        {
            if (entries[j].inodeID == -1)
                continue;

            int id = entries[j].inodeID;
            if (id >= 0 && id < INODE_COUNT)
                refCount[id]++;
        }
    }

    // 确保 lost+found 存在
    int lostID = findLostFound();
    if (lostID == -1)
    {
        lostID = createLostFound();
    }

    if (lostID == -1)
        return false;

    Inode& lost = inodeTable->getInode(lostID);

    // 把孤儿移到 lost+found
    for (int i = 1; i < INODE_COUNT; i++)
    {
        Inode& inode = inodeTable->getInode(i);

        if (!inode.used)
            continue;
        if (refCount[i] != 0)
            continue;
        if (i == lostID)
            continue;

        std::string name = "inode_" + std::to_string(i);

        if (!directory->addEntry(lost.dataBlock, name.c_str(), i))
            return false;

        inode.parent = lostID;
    }

    return inodeTable->save();
}