#include "Disk.h"
#include "SuperBlock.h"
#include "Bitmap.h"
#include "InodeTable.h"
#include "FileSystem.h"
#include "Directory.h"
#include "DirectoryEntry.h"

#include <iostream>
#include <cstring>

int main()
{
   FileSystem fs;


    // 创建磁盘
    if(!fs.create("disk.img"))
    {
        std::cout<<"Create Disk Failed"<<std::endl;
        return 0;
    }

    // 打开磁盘（create 内部会关闭，必须重新打开）
    if(!fs.open("disk.img"))
    {
        std::cout<<"Open Disk Failed"<<std::endl;
        return 0;
    }

    // 格式化
    if(!fs.format())
    {
        std::cout<<"Format Failed"<<std::endl;
        return 0;
    }


    std::cout<<"Format Success"<<std::endl;


    /*
        创建目录结构:

        /
        |
        A
        |
        B
        |
        C

    */


    std::cout<<"\n===== mkdir test ====="<<std::endl;


    if(fs.mkdir("A"))
        std::cout<<"mkdir A Success"<<std::endl;
    else
        std::cout<<"mkdir A Failed"<<std::endl;



    if(fs.cd("A"))
        std::cout<<"cd A Success"<<std::endl;



    if(fs.mkdir("B"))
        std::cout<<"mkdir B Success"<<std::endl;
    else
        std::cout<<"mkdir B Failed"<<std::endl;



    if(fs.cd("B"))
        std::cout<<"cd B Success"<<std::endl;



    if(fs.mkdir("C"))
        std::cout<<"mkdir C Success"<<std::endl;
    else
        std::cout<<"mkdir C Failed"<<std::endl;



    std::cout<<"\n===== pwd test ====="<<std::endl;


    fs.pwd();



    /*
        测试 cd .
    */

    std::cout<<"\n===== cd . test ====="<<std::endl;


    if(fs.cd("."))
        std::cout<<"cd . Success"<<std::endl;
    else
        std::cout<<"cd . Failed"<<std::endl;


    fs.pwd();



    /*
        测试 cd ..
    */

    std::cout<<"\n===== cd .. test ====="<<std::endl;


    if(fs.cd(".."))
        std::cout<<"cd .. Success"<<std::endl;
    else
        std::cout<<"cd .. Failed"<<std::endl;


    fs.pwd();



    /*
        再返回根目录
    */

    std::cout<<"\n===== return root ====="<<std::endl;


    fs.cd("..");
    fs.cd("..");


    fs.pwd();



    /*
        测试 ls
    */

    std::cout<<"\n===== root ls ====="<<std::endl;

    fs.ls();



    /*
        再进入 A/B

        测试当前位置 ls
    */


    std::cout<<"\n===== enter A/B ====="<<std::endl;


    fs.cd("A");
    fs.cd("B");


    std::cout<<"current path:"<<std::endl;

    fs.pwd();



    std::cout<<"\n===== B ls ====="<<std::endl;

    fs.ls();



    return 0;
}