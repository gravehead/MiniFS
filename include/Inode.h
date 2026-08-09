#pragma once

#include "Layout.h"

struct Inode    //占16B
{
    int id;            //inode编号
    bool used;         //是否使用
    bool isDirectory;  //是否是目录
    int fileSize;      //文件大小
    int dataBlock;     //数据所在block
    int parent;        //父目录
};