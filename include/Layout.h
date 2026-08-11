#pragma once


// 磁盘布局
constexpr int SUPER_BLOCK = 0;

constexpr int BITMAP_BLOCK = 1;


// inode区域
constexpr int INODE_START_BLOCK = 2;

// 4096 inodes, 204 per block (4096 / 20 bytes per Inode), need ceil(4096/204) = 21 blocks
constexpr int INODE_BLOCK_COUNT = 21;

constexpr int INODE_COUNT = 4096;

constexpr int DATA_START_BLOCK =
    INODE_START_BLOCK + INODE_BLOCK_COUNT;

constexpr int INVALID_BLOCK = -1;

constexpr int NAME_LENGTH = 32;

constexpr int BLOCK_SIZE = 4096;
