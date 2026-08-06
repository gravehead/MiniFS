#include "Disk.h"

Disk::Disk()
{
    
}

bool Disk::create(const std::string& filename)
{
    diskFile.open(filename, std::ios::out | std::ios::binary | std::ios::trunc);
    if(!diskFile.is_open())
        return false;
    
    //预分配4MB空间，全部填0
    char buffer[BLOCK_SIZE] = {0};
    for (int i = 0; i < BLOCK_COUNT; i++)
    {
        diskFile.write(buffer, BLOCK_SIZE);
    }

    //确保写入磁盘
    diskFile.flush();

    diskFile.close();
    return true;
}

bool Disk::open(const std::string& filename)
{
    diskFile.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    return diskFile.is_open();
}

void Disk::close()
{
    if(diskFile.is_open())
        diskFile.close();
}

bool Disk::readBlock(int blockID, char* buffer)
{
    if(blockID < 0 || blockID >= BLOCK_COUNT)
        return false;

    if(!diskFile.is_open() || buffer == nullptr)
        return false;
    
    // 清除之前可能存在的错误状态
    diskFile.clear();
    //计算偏移位置
    std::streamoff offset =
        static_cast<std::streamoff>(blockID) * BLOCK_SIZE;
    //定位到起始位置
    diskFile.seekg(offset, std::ios::beg);

    if(diskFile.fail()) 
        return false;

    diskFile.read(buffer, BLOCK_SIZE);
    return !diskFile.fail();
}

bool Disk::writeBlock(int blockID, const char* buffer)
{
    if (blockID < 0 || blockID >= BLOCK_COUNT)
    {
        return false;
    }

    if (!diskFile.is_open())
    {
        return false;
    }

    if (buffer == nullptr)
    {
        return false;
    }

    diskFile.clear();

    std::streamoff offset =
        static_cast<std::streamoff>(blockID) * BLOCK_SIZE;

    diskFile.seekp(offset, std::ios::beg);

    if (!diskFile)
    {
        return false;
    }

    diskFile.write(buffer, BLOCK_SIZE);

    if (!diskFile)
    {
        return false;
    }

    diskFile.flush();

    return true;
}