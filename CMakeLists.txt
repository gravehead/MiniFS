cmake_minimum_required(VERSION 3.20)

project(MiniFS)

set(CMAKE_CXX_STANDARD 17)

include_directories(include)

add_executable(MiniFS
    src/main.cpp
    src/Disk.cpp
    src/SuperBlock.cpp
    src/BitMap.cpp
    src/InodeTable.cpp
    src/DirectoryEntry.cpp
    src/FileSystem.cpp
    src/Directory.cpp
    src/Shell.cpp
    src/Fsck.cpp
    src/BufferCache.cpp
)