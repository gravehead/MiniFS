#pragma once

#include "Layout.h"

#include <fstream>
#include <string>


class Disk
{
public:
    static const int BLOCK_SIZE = 4096;     //块大小
    static const int BLOCK_COUNT = 1024;    //块数量

    Disk();

    bool create(const std::string& filename); //创建磁盘文件
    bool open(const std::string& filename);  //打开磁盘文件
    void close();  //关闭磁盘文件

    bool readBlock(int blockID, char* buffer);
    bool writeBlock(int blockID, const char* buffer);

private:
    std::fstream diskFile;  //磁盘文件流
};