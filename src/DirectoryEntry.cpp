#include "DirectoryEntry.h"

#include <cstring>

DirectoryEntry::DirectoryEntry()
{
    memset(name, 0, nameLength);
    inodeID = INVALID_BLOCK;
}

void DirectoryEntry::setName(const char* filename)
{
    strncpy(
        name,
        filename,
        nameLength -1
    );

    name[NAME_LENGTH-1] = '\0';
}