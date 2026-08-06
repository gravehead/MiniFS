#include "FileSystem.h"

FileSystem::FileSystem()
{
    superBlock = new SuperBlock(&disk);
    bitmap = new Bitmap(&disk);
    inodeTable = new InodeTable(&disk);
    directory = new Directory(&disk);
}

FileSystem::~FileSystem()
{
    delete superBlock;
    delete bitmap;
    delete inodeTable;
    delete directory;
}

bool FileSystem::create(const std::string& filename)
{
    return disk.create(filename);
}

bool FileSystem::open(const std::string& filename)
{
    return disk.open(filename);
}

bool FileSystem::format()
{
    if(!superBlock->format())
        return false;

    if(!bitmap->format())
        return false;

    if(!inodeTable->format())
        return false;

    // 给根目录分配一个数据块
    int rootBlock = bitmap->allocateBlock();

    if(rootBlock == -1)
        return false;

    Inode& root = inodeTable->getInode(0);
    root.id = 0;
    root.used = true;
    root.isDirectory = true;
    root.fileSize = 0;
    root.dataBlock = rootBlock;

    if(!inodeTable->save())
        return false;

    if(!directory->formatDirectory(rootBlock))
        return false;

    return true;
}

bool FileSystem::createFile(const char* filename)  //8.6
{
    Inode& root = inodeTable->getInode(0);
    int rootBlock = root.dataBlock;
    if (directory->findEntry(rootBlock, filename) != -1)
        return false;

    int inodeID = inodeTable->allocateInode();
    if(inodeID == -1)
        return false;

    int blockID = bitmap->allocateBlock();
    if(blockID == -1)
    {
    inodeTable->freeInode(inodeID);
    return false;
    }

    Inode& inode = inodeTable->getInode(inodeID);
    inode.id = inodeID;
    inode.used = true;
    inode.isDirectory = false;
    inode.fileSize = 0;
    inode.dataBlock = blockID;

    if(!inodeTable->save())
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        return false;
    }

    if (!directory->addEntry(rootBlock, filename, inodeID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        return false;
    }
    return true;
}

bool FileSystem::writeFile(const char* filename, const char* data)
{
    Inode& root = inodeTable->getInode(0);
    int rootBlock = root.dataBlock;

    int inodeID = directory->findEntry(rootBlock, filename);

    if (inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);
    if (inode.isDirectory)
        return false;

    int length = strlen(data);
    if (length > Disk::BLOCK_SIZE)
        return false;

    char buffer[Disk::BLOCK_SIZE]={0};
    memcpy(buffer, data, length);
    
    if (!disk.writeBlock(inode.dataBlock, buffer))
        return false;

    inode.fileSize = length;
    if (!inodeTable->save())
        return false;
    
    return true;
}

bool FileSystem::readFile(const char* filename, char* buffer)
{
    Inode& root = inodeTable->getInode(0);
    int rootBlock = root.dataBlock;

    int inodeID = directory->findEntry(rootBlock, filename);

    if (inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);
    if (inode.isDirectory)
        return false;

    if (!disk.readBlock(inode.dataBlock, buffer))
        return false;

    // 保证字符串结束
    if (inode.fileSize < Disk::BLOCK_SIZE)
        buffer[inode.fileSize] = '\0';


    return true;
}

bool FileSystem::deleteFile(const char* filename)
{
    Inode& root = inodeTable->getInode(0);
    int rootBlock = root.dataBlock;

    int inodeID = directory->findEntry(rootBlock, filename);

    if (inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);
    
    if (inode.isDirectory)
        return false;

    if(!directory->removeEntry(rootBlock, filename))
        return false;

    if(!bitmap->freeBlock(inode.dataBlock))
        return false;

    if(!inodeTable->freeInode(inodeID))
        return false;

    if(!inodeTable->save())
        return false;

    return true;
}