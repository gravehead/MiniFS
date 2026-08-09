#include "FileSystem.h"

#include <iostream>
#include <vector>

FileSystem::FileSystem()
{
    superBlock = new SuperBlock(&disk);
    bitmap = new Bitmap(&disk);
    inodeTable = new InodeTable(&disk);
    directory = new Directory(&disk);

    currentDirectory = 0;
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
    root.parent = -1;

    if(!directory->formatDirectory(rootBlock))
        return false;

    if(!inodeTable->save())
        return false;

    return true;
}

bool FileSystem::createFile(const char* filename)  //8.6
{
    Inode& current = inodeTable->getInode(currentDirectory);

    int currentBlock = current.dataBlock;
    if (directory->findEntry(currentBlock, filename) != -1)
        return false;

    int inodeID = inodeTable->allocateInode();
    if(inodeID == -1)
        return false;

    int blockID = bitmap->allocateBlock();
    if(blockID == -1)
    {
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    Inode& inode = inodeTable->getInode(inodeID);
    inode.id = inodeID;
    inode.used = true;
    inode.isDirectory = false;
    inode.fileSize = 0;
    inode.dataBlock = blockID;
    inode.parent = currentDirectory;

    if(!inodeTable->save())
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    if (!directory->addEntry(currentBlock, filename, inodeID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }
    return true;
}

bool FileSystem::writeFile(const char* filename, const char* data)
{
    Inode& current = inodeTable->getInode(currentDirectory);

    int currentBlock = current.dataBlock;

    int inodeID = directory->findEntry(currentBlock, filename);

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
    Inode& current = inodeTable->getInode(currentDirectory);

    int currentBlock = current.dataBlock;

    int inodeID = directory->findEntry(currentBlock, filename);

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
    Inode& current = inodeTable->getInode(currentDirectory);

    int currentBlock = current.dataBlock;

    int inodeID = directory->findEntry(currentBlock, filename);

    if (inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if (inode.isDirectory)
        return false;

    if(!directory->removeEntry(currentBlock, filename))
        return false;

    if(!inodeTable->freeInode(inodeID))
        return false;

    if(!bitmap->freeBlock(inode.dataBlock))
        return false;

    if(!inodeTable->save())
        return false;

    return true;
}

bool FileSystem::ls()
{
    Inode& current = inodeTable->getInode(currentDirectory);

    return directory->list(current.dataBlock);
}

bool FileSystem::mkdir(const char* dirname)
{
    Inode& current = inodeTable->getInode(currentDirectory);

    int currentBlock = current.dataBlock;

    if (directory->findEntry(currentBlock, dirname) != -1)
        return false;

    int inodeID = inodeTable->allocateInode();

    if(inodeID == -1)
        return false;

    int blockID = bitmap->allocateBlock();

    if(blockID == -1)
    {
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    Inode& inode = inodeTable->getInode(inodeID);
    inode.id = inodeID;
    inode.used = true;
    inode.isDirectory = true;
    inode.fileSize = 0;
    inode.dataBlock = blockID;
    inode.parent = currentDirectory;

    if (!directory->formatDirectory(blockID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    if(!inodeTable->save())
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    if (!directory->addEntry(currentBlock, dirname, inodeID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    return true;
}

bool FileSystem::cd(const char* dirname)
{
    // 当前目录
    if(strcmp(dirname,".")==0)
    {
        return true;
    }
    // 返回父目录
    if(strcmp(dirname,"..")==0)
    {
        if(currentDirectory == 0)
            return true;

        Inode& current = inodeTable->getInode(currentDirectory);
        currentDirectory = current.parent;

        return true;
    }

    Inode& current = inodeTable->getInode(currentDirectory);
    int inodeID = directory->findEntry(current.dataBlock, dirname);
    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(!inode.isDirectory)
        return false;

    currentDirectory = inodeID;

    return true;
}

bool FileSystem::pwd()
{
    if(currentDirectory == 0)
    {
        std::cout << "/" << std::endl;
        return true;
    }

    std::vector<std::string> path;

    int current = currentDirectory;

    while(current != 0)
    {
        Inode& inode = inodeTable->getInode(current);
        int parent = inode.parent;

        Inode& parentInode = inodeTable->getInode(parent);

        char buffer[Disk::BLOCK_SIZE]={0};
        disk.readBlock(parentInode.dataBlock,buffer);

        DirectoryEntry* entries =
            reinterpret_cast<DirectoryEntry*>(buffer);

        for(int i=0; i< Directory::DIRECTORYENTRY_NUM; i++)
        {
            if(entries[i].inodeID == current)
            {
                path.push_back(entries[i].name);
                break;
            }
        }
        current = parent;
    }

    std::cout<<"/";

    for(auto it=path.rbegin(); it!=path.rend(); it++)
    {
        std::cout<<*it<<"/";
    }

    std::cout<<std::endl;

    return true;
}