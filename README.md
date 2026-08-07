# MiniFS

一个基于C++实现的小型文件系统。


## Features

- Block-based virtual disk
- SuperBlock management
- Bitmap block allocation
- Inode based file management
- Directory Entry
- File create/read/write/delete

## Architecture

Disk
 |
SuperBlock
 |
Bitmap
 |
InodeTable
 |
Directory
 |
FileSystem

disk.img（4MB）

Block 0      SuperBlock
Block 1      Block Bitmap
Block 2~17   Inode Table
Block 18~1023 Data Block


## Build

mkdir build

cd build

cmake ..

cmake --build .

//.\MiniFS.exe


## Example

create file

write file

read file

delete file