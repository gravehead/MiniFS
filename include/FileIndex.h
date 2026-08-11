#pragma once

#include "Layout.h"

struct FileIndex
{
    int blocks[BLOCK_SIZE / sizeof(int)];
};