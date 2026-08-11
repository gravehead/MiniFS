# MiniFS

A simple Unix-like file system implemented in C++.

MiniFS is a lightweight educational file system designed to simulate the basic mechanisms of a real operating system file system, including block storage management, inode-based file management, directory hierarchy, path resolution, persistent storage and an interactive shell.

The project is implemented in C++ and aims to demonstrate the fundamental concepts behind modern file systems.


---

# Overview

MiniFS implements a simplified Unix-like file system with the following components:

- Block-based disk simulation
- Bitmap-based block allocation
- Inode-based file management
- Directory hierarchy management
- Multi-block file storage using index blocks
- File read/write operations
- Interactive shell interface


---

# Features


## Storage Management

- Simulated block device
- Fixed-size block read/write
- Bitmap based block allocation
- Persistent storage using disk image file
- Disk mounting support


## File Management

- Inode based file management
- File creation and deletion
- File read/write
- Multi-block file support
- File overwrite support
- Index block based file storage


## Directory Management

- Hierarchical directory structure
- Directory creation and deletion
- Absolute path support
- Relative path support
- Current directory management
- Parent directory tracking


## Shell Interface

MiniFS provides an interactive command line interface similar to Unix shell.

Supported commands:

| Command | Description |
|---------|-------------|
| ls | List current directory |
| tree | Display directory tree |
| pwd | Show current path |
| cd <path> | Change directory |
| mkdir <name> | Create directory |
| rmdir <name> | Remove empty directory |
| touch <file> | Create file |
| write <file> <data> | Write file content |
| cat <file> | Read file content |
| rm <file> | Delete file |
| stat <path> | Show inode information |
| help | Show command list |
| exit | Exit MiniFS |


---

# Project Structure

```
MiniFS
|
├── include
│   ├── Disk.h
│   ├── SuperBlock.h
│   ├── Bitmap.h
│   ├── Inode.h
│   ├── InodeTable.h
│   ├── Directory.h
│   ├── DirectoryEntry.h
│   ├── FileIndex.h
│   ├── FileSystem.h
│   └── Shell.h
|
├── src
│   ├── Disk.cpp
│   ├── SuperBlock.cpp
│   ├── Bitmap.cpp
│   ├── InodeTable.cpp
│   ├── Directory.cpp
│   ├── FileSystem.cpp
│   ├── Shell.cpp
│   └── main.cpp
|
├── CMakeLists.txt
|
└── README.md
```


---

# Architecture

The overall architecture:

```
+----------------+
|     Shell      |
+----------------+
        |
        |
+----------------+
|  FileSystem    |
+----------------+
        |
        |
+------------------------------+
| Directory | Inode | Bitmap   |
+------------------------------+
        |
        |
+----------------+
|     Disk       |
+----------------+
        |
        |
     disk.img
```


---

# Module Description


## Disk

Responsible for simulated disk operations.

Main functions:

- Create disk image
- Open disk image
- Read block
- Write block


The disk is divided into fixed-size blocks.

Each block has the same size and is accessed through block number.


---

## Bitmap

Responsible for data block allocation.

Functions:

- Allocate free block
- Release block
- Maintain block usage information


Bitmap is used to track available data blocks.


---

## InodeTable

Responsible for inode management.

Functions:

- Allocate inode
- Release inode
- Save inode table
- Load inode table


Each file or directory is represented by an inode.


---

## Directory

Responsible for directory entries.

Functions:

- Add directory entry
- Remove directory entry
- Search file/directory
- List directory contents


Directory entries store:

- File name
- Corresponding inode number


---

## FileSystem

Provides high-level file system operations:

- createFile
- deleteFile
- writeFile
- readFile
- mkdir
- rmdir
- cd
- pwd
- tree
- stat


It connects low-level storage management modules and provides user-level file operations.


---

## Shell

Provides an interactive command line interface.

It parses user commands and calls corresponding file system operations.


---

# Disk Layout

MiniFS uses a fixed disk layout.

```
Block 0
+----------------+
|  SuperBlock    |
+----------------+


Block 1
+----------------+
|    Bitmap      |
+----------------+


Block 2 ~ 22
+----------------+
|  Inode Table   |
+----------------+


Block 23 ~
+----------------+
|  Data Blocks   |
+----------------+
```


---

# Core Data Structures


## Inode

Each file or directory is represented by an inode.

```cpp
struct Inode
{
    int id;

    bool used;

    bool isDirectory;

    int fileSize;

    int dataBlock;

    int parent;
};
```


Fields:

| Field | Description |
|------|-------------|
| id | inode number |
| used | whether inode is allocated |
| isDirectory | file or directory |
| fileSize | file size |
| dataBlock | data block or index block address |
| parent | parent directory inode |


---

## FileIndex

MiniFS uses an index block to support multi-block files.

Structure:

```
Inode

 |
 |
 v

Index Block

 |
 +---- Data Block 0
 |
 +---- Data Block 1
 |
 +---- Data Block 2
```


The inode stores the index block address.

The index block stores the addresses of actual data blocks.

This allows one file to occupy multiple blocks.


---

# File Operations


## File Creation

When creating a file:

1. Allocate inode
2. Allocate index block
3. Initialize inode information
4. Initialize empty FileIndex
5. Add directory entry


---

## File Writing

Writing process:

1. Locate inode
2. Calculate required data blocks
3. Allocate missing blocks
4. Release unnecessary blocks
5. Write data blocks
6. Update index block
7. Update inode size


---

## File Reading

Reading process:

1. Locate inode
2. Read index block
3. Read corresponding data blocks
4. Combine file content


---

## File Deletion

Deleting process:

1. Remove directory entry
2. Release data blocks
3. Release index block
4. Release inode


---

# Build


## Requirements

- C++17
- CMake
- Ninja / Make


## Compile

```bash
mkdir build

cd build

cmake ..

cmake --build .
```


## Run

```bash
./MiniFS
```


---

# Demo


## Directory Operations

```
MiniFS:/> mkdir A
mkdir success

MiniFS:/> cd A
cd success

MiniFS:/A/> mkdir B
mkdir success

MiniFS:/A/> cd B
cd success

MiniFS:/A/B/> pwd

/A/B/
```


---

## File Operations

```
MiniFS:/A/B/> touch test.txt

create success


MiniFS:/A/B/> write test.txt hello MiniFS

write success


MiniFS:/A/B/> cat test.txt

hello MiniFS
```


---

## Tree Command

```
MiniFS:/> tree

/

    |-- A/

        |-- B/

            |-- test.txt
```


---

## Stat Command

```
MiniFS:/> stat /A/B/test.txt

inode: 3

type: file

size: 12

index block: 26

data blocks:
  27
```


---

# Future Improvements

Possible extensions:

- File permission system
- Hard link support
- Symbolic link support
- Buffer cache
- More efficient directory structure
- Multi-level indexing for larger files


---

# About

MiniFS is an educational Unix-like file system implemented in C++ to explore the fundamental concepts of operating system storage management and file system design.