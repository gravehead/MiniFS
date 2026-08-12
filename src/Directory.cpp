#include "Directory.h"

#include <cstring>
#include <iostream>

Directory::Directory(Disk* disk, BufferCache* cache)
{
    this->disk = disk;
    this->cache = cache;
}

bool Directory::formatDirectory(int blockID)
{
    DirectoryEntry entries[DIRECTORYENTRY_NUM];
    memset(entries, 0, sizeof(entries));

    for (int i = 0; i < DIRECTORYENTRY_NUM; i++)
    {
        entries[i].inodeID = -1;
    }

    char buffer[Disk::BLOCK_SIZE] = {0};
    memcpy(buffer, entries, sizeof(entries));

    return cache->writeBlock(blockID, buffer);
}

int Directory::findEntry(int directoryBlock, const char* name)
{
    char* buffer = cache->readBlock(directoryBlock);

    if (buffer == nullptr)
        return -1;

    DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

    for (int i = 0; i < DIRECTORYENTRY_NUM; i++)
    {
        if (entries[i].inodeID == -1)
            continue;

        if (strcmp(entries[i].name, name) == 0)
            return entries[i].inodeID;
    }

    return -1;
}

bool Directory::addEntry(int directoryBlock, const char* name, int inodeID)
{
    if (findEntry(directoryBlock, name) != -1)
        return false;

    char* buffer = cache->readBlock(directoryBlock);
    if (buffer == nullptr)
        return false;

    DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

    bool added = false;

    for (int i = 0; i < DIRECTORYENTRY_NUM; i++)
    {
        if (entries[i].inodeID != -1)
            continue;

        entries[i].setName(name);
        entries[i].inodeID = inodeID;
        added = true;
        break;
    }

    if (!added)
        return false;

    if (!cache->writeBlock(directoryBlock, buffer))
        return false;

    return true;
}

bool Directory::removeEntry(int directoryBlock, const char* name)
{
    if (findEntry(directoryBlock, name) == -1)
        return false;

    char* buffer = cache->readBlock(directoryBlock);
    if (buffer == nullptr)
        return false;

    DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

    bool removed = false;

    for (int i = 0; i < DIRECTORYENTRY_NUM; i++)
    {
        if (entries[i].inodeID == -1)
            continue;

        if (strcmp(entries[i].name, name) == 0)
        {
            memset(entries[i].name, 0, NAME_LENGTH);
            entries[i].inodeID = -1;
            removed = true;
            break;
        }
    }

    if (!removed)
        return false;

    if (!cache->writeBlock(directoryBlock, buffer))
        return false;

    return true;
}

bool Directory::list(int directoryBlock)
{
    char* buffer = cache->readBlock(directoryBlock);
    if (buffer == nullptr)
        return false;

    DirectoryEntry* entries =
        reinterpret_cast<DirectoryEntry*>(buffer);

    for (int i = 0; i < DIRECTORYENTRY_NUM; i++)
    {
        if (entries[i].inodeID != -1)
        {
            std::cout << entries[i].name << " " << entries[i].inodeID << std::endl;
        }
    }

    return true;
}