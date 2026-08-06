#pragma once

#include "Layout.h"

class DirectoryEntry
{
public:
    static const int nameLength = NAME_LENGTH;
    char name[nameLength];
    int inodeID;

public:
    DirectoryEntry();

    void setName(const char* filename);
};