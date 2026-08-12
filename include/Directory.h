#pragma once

#include "Layout.h"
#include "Disk.h"
#include "BufferCache.h"
#include "DirectoryEntry.h"

class Directory
{
private:
    Disk* disk;
    BufferCache* cache;

public:
    Directory(Disk* disk, BufferCache* cache);
    static const int DIRECTORYENTRY_NUM = Disk::BLOCK_SIZE / sizeof(DirectoryEntry);

    bool formatDirectory(int blockID);

    bool addEntry(int directoryBlock, const char* name, int inodeID);
    int findEntry(int directoryBlock, const char* name);
    bool removeEntry(int directoryBlock, const char* name);

    bool list(int directoryBlock);
};