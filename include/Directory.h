#pragma once

#include "Layout.h"
#include "Disk.h"
#include "DirectoryEntry.h"

class Directory
{
private:
    Disk* disk;
    
public:
    Directory(Disk* disk);
    static const int DIRECTORYENTRY_NUM = Disk::BLOCK_SIZE / sizeof(DirectoryEntry);

    bool formatDirectory(int blockID);

    bool addEntry(int directoryBlock, const char* name, int inodeID);
    int findEntry(int directoryBlock, const char* name);
    bool removeEntry(int directoryBlock, const char* name);

    bool list(int directoryBlock);
};