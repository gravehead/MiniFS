#include <iostream>
#include <sstream>

#include <FileIndex.h>
#include "FileSystem.h"

FileSystem::FileSystem()
{
    cache = new BufferCache(&disk);

    superBlock = new SuperBlock(&disk);
    bitmap = new Bitmap(&disk, cache);
    inodeTable = new InodeTable(&disk, cache);
    directory = new Directory(&disk, cache);

    currentDirectory = 0;
}

FileSystem::~FileSystem()
{
    cache->flush();
    delete superBlock;
    delete bitmap;
    delete inodeTable;
    delete directory;
    delete cache;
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
    root.permission = 755;

    if(!directory->formatDirectory(rootBlock))
        return false;

    if(!inodeTable->save())
        return false;

    return true;
}

bool FileSystem::mount()
{
    if(!superBlock->load())
        return false;

    if (superBlock->getTotalBlocks() != Disk::BLOCK_COUNT)
        return false;

    if(!bitmap->load())
        return false;

    if(!inodeTable->load())
        return false;

    currentDirectory = 0;

    return true;
}

bool FileSystem::createFile(const char* filename)  //8.6
{
    if (filename == nullptr)
        return false;

    int parentDirectory;
    std::string fileName;

    if(!resolveParentPath(filename, parentDirectory, fileName))
        return false;

    // 获取父目录 inode
    Inode& parent = inodeTable->getInode(parentDirectory);

    if (!parent.isDirectory)
        return false;

    int currentBlock = parent.dataBlock;
    // 检查同名文件/目录是否已经存在
    if (directory->findEntry(currentBlock, fileName.c_str()) != -1)
        return false;
    // 分配 inode
    int inodeID = inodeTable->allocateInode();

    if (inodeID == -1)
        return false;
    // 分配索引块
    int indexBlock = bitmap->allocateBlock();

    if(indexBlock == -1)
    {
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    // 初始化 inode
    Inode& inode = inodeTable->getInode(inodeID);

    inode.id = inodeID;
    inode.used = true;
    inode.isDirectory = false;
    inode.fileSize = 0;
    inode.dataBlock = indexBlock;
    inode.parent = parentDirectory;
    inode.permission = 644;

    FileIndex index;

    for(int i=0;i<BLOCK_SIZE/sizeof(int);i++)
    {
        index.blocks[i] = INVALID_BLOCK;
    }

    if(!disk.writeBlock(indexBlock, reinterpret_cast<char*>(&index)))
    {
        bitmap->freeBlock(indexBlock);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    // 保存 inode
    if (!inodeTable->save())
    {
        bitmap->freeBlock(indexBlock);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    // 添加目录项
    if (!directory->addEntry(currentBlock, fileName.c_str(), inodeID))
    {
        bitmap->freeBlock(indexBlock);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    return true;
}

bool FileSystem::writeFile(const char* filename, const char* data)
{
    int inodeID = getInodeByPath(filename);

    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(inode.isDirectory)
        return false;

    int length = strlen(data);
    int needBlocks = (length + BLOCK_SIZE - 1) / BLOCK_SIZE;

    if(needBlocks > BLOCK_SIZE / sizeof(int))
        return false;

    // 读取索引块
    char indexBuffer[BLOCK_SIZE]={0};

    if(!disk.readBlock(inode.dataBlock, indexBuffer))
        return false;
    FileIndex* index = reinterpret_cast<FileIndex*>(indexBuffer);

    // 释放多余数据块
    for(int i=needBlocks; i<BLOCK_SIZE/sizeof(int); i++)
    {
        if(index->blocks[i] != INVALID_BLOCK)
        {
            bitmap->freeBlock(index->blocks[i]);
            index->blocks[i] = INVALID_BLOCK;
        }
    }

    // 申请不足的数据块
    for(int i=0;i<needBlocks;i++)
    {
        if(index->blocks[i] == INVALID_BLOCK)
        {
            int block = bitmap->allocateBlock();

            if(block == -1)
                return false;
            index->blocks[i] = block;
        }
    }

    // 写数据
    int offset = 0;
    int remain = length;


    for(int i=0;i<needBlocks;i++)
    {
        char buffer[BLOCK_SIZE]={0};
        int writeSize = remain > BLOCK_SIZE ? BLOCK_SIZE : remain;

        memcpy(buffer, data + offset, writeSize);

        if(!disk.writeBlock(index->blocks[i], buffer))
            return false;

        offset += writeSize;
        remain -= writeSize;
    }

    // 保存索引
    if(!disk.writeBlock(inode.dataBlock, indexBuffer))
        return false;

    inode.fileSize = length;

    return inodeTable->save();
}

bool FileSystem::readFile(const char* filename,char* buffer)
{
    int inodeID = getInodeByPath(filename);

    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(inode.isDirectory)
        return false;

    // 文件大小为0
    if(inode.fileSize == 0)
    {
        buffer[0] = '\0';
        return true;
    }
    
    // 读取索引块
    char indexBuffer[BLOCK_SIZE]={0};

    if(!disk.readBlock(inode.dataBlock, indexBuffer))
        return false;

    FileIndex* index = reinterpret_cast<FileIndex*>(indexBuffer);

    // 计算需要多少数据块
    int needBlocks = (inode.fileSize + BLOCK_SIZE - 1) / BLOCK_SIZE;
    int offset = 0;

    // 读取每一个数据块
    for(int i=0;i<needBlocks;i++)
    {
        if(index->blocks[i] == INVALID_BLOCK)
            return false;

        char blockBuffer[BLOCK_SIZE]={0};
        if(!disk.readBlock(index->blocks[i], blockBuffer))
            return false;

        int readSize = inode.fileSize - offset;

        if(readSize > BLOCK_SIZE)
            readSize = BLOCK_SIZE;

        memcpy(buffer + offset, blockBuffer, readSize);

        offset += readSize;
    }

    // 添加字符串结束符
    buffer[inode.fileSize]='\0';

    return true;
}

bool FileSystem::deleteFile(const char* filename)
{
    if(filename == nullptr)
        return false;

    int parentID;
    std::string name;

    if(!resolveParentPath(filename,parentID,name))
        return false;

    Inode& parent = inodeTable->getInode(parentID);

    if(!parent.isDirectory)
        return false;

    int inodeID = directory->findEntry(parent.dataBlock, name.c_str());

    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(inode.isDirectory)
        return false;

    // 读取索引块
    char indexBuffer[Disk::BLOCK_SIZE]={0};

    if(!disk.readBlock(inode.dataBlock, indexBuffer))
        return false;


    FileIndex* index = reinterpret_cast<FileIndex*>(indexBuffer);

    // 释放数据块
    for(int i=0; i<BLOCK_SIZE/sizeof(int); i++)
    {
        if(index->blocks[i] != INVALID_BLOCK)
        {
            bitmap->freeBlock(index->blocks[i]);
            index->blocks[i]=INVALID_BLOCK;
        }
    }

    // 删除目录项
    if(!directory->removeEntry(parent.dataBlock, name.c_str()))
        return false;

    // 释放索引块
    bitmap->freeBlock(inode.dataBlock);

    // 释放inode
    if(!inodeTable->freeInode(inodeID))
        return false;

    return inodeTable->save();
}

bool FileSystem::ls()
{
    Inode& current = inodeTable->getInode(currentDirectory);

    return directory->list(current.dataBlock);
}

bool FileSystem::mkdir(const char* dirname)
{
    int parentID;
    std::string name;

    if(!resolveParentPath(dirname, parentID, name))
        return false;
    
    Inode& current = inodeTable->getInode(parentID);

    int currentBlock = current.dataBlock;

    if (directory->findEntry(currentBlock,name.c_str()) != -1)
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
    inode.parent = parentID;
    inode.permission = 755;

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

    if (!directory->addEntry(currentBlock,name.c_str(),inodeID))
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
    if(dirname[0]=='/')
    {
        int inodeID = resolvePath(dirname);
        if(inodeID == -1)
        return false;

        Inode& inode = inodeTable->getInode(inodeID);
        if(!inode.isDirectory)
            return false;

        currentDirectory = inodeID;
        return true;
    }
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
    std::cout << getCurrentPath() << std::endl;
    return true;
}

bool FileSystem::tree()
{
    std::cout << "/" << std::endl;

    treeRecursive(0,1);

    return true;
}

std::string FileSystem::getCurrentPath()
{
    if(currentDirectory == 0)
        return "/";
    std::vector<std::string> path;

    int current = currentDirectory;

    while(current != 0)
    {
        Inode& inode = inodeTable->getInode(current);
        int parent = inode.parent;

        Inode& parentInode = inodeTable->getInode(parent);

        char buffer[Disk::BLOCK_SIZE]={0};
        if(!disk.readBlock(parentInode.dataBlock, buffer))
            break;

        DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);
        for(int i=0;i<Directory::DIRECTORYENTRY_NUM;i++)
        {
            if(entries[i].inodeID == current)
            {
                path.push_back(entries[i].name);
                break;
            }
        }
        current = parent;
    }

    std::string result="/";

    for(auto it=path.rbegin(); it!=path.rend(); it++)
    {
        result += *it;
        result += "/";
    }
    return result;
}

int FileSystem::resolvePath(const char* path)
{
    if(path == nullptr)
        return -1;

    std::string str(path);

    // 根目录
    if(str == "/")
        return 0;

    std::vector<std::string> names;
    std::stringstream ss(str);
    std::string temp;

    while(std::getline(ss,temp,'/'))
    {
        if(temp.empty())
            continue;
        names.push_back(temp);
    }

    int current = 0;

    for(auto& name : names)
    {
        Inode& inode = inodeTable->getInode(current);

        if(!inode.isDirectory)
            return -1;

        int next = directory->findEntry(inode.dataBlock, name.c_str());

        if(next == -1)
            return -1;

        current = next;
    }

    return current;
}

int FileSystem::getInodeByPath(const char* path)
{
    if(path[0]=='/')
        return resolvePath(path);

    Inode& current = inodeTable->getInode(currentDirectory);

    return directory->findEntry(current.dataBlock, path);
}

bool FileSystem::splitPath(const char* path, std::string& parent, std::string& name)
{
    std::string str(path);
    size_t pos=str.find_last_of('/');

    if(pos==std::string::npos)
    {
        parent="";
        name=str;
    }
    else
    {
        parent=str.substr(0,pos);

        if(parent.empty())
            parent="/";

        name=str.substr(pos+1);
    }

    return !name.empty();
}

bool FileSystem::resolveParentPath(const char* path, int& parentID, std::string& name)
{
    if(path == nullptr)
        return false;

    std::string str(path);

    if(str.empty())
        return false;

    // 绝对路径
    if(str[0] == '/')
    {
        size_t pos = str.find_last_of('/');

        if(pos == str.size()-1)
            return false;


        name = str.substr(pos + 1);

        if(pos == 0)
        {
            parentID = 0;
        }
        else
        {
            std::string parentPath =
                str.substr(0,pos);


            parentID =
                resolvePath(parentPath.c_str());


            if(parentID == -1)
                return false;
        }
    }
    // 相对路径
    else
    {
        parentID = currentDirectory;
        name = str;
    }

    return true;
}

bool FileSystem::rmdir(const char* dirname)
{
    if(dirname == nullptr)
        return false;

    int parentID;
    std::string name;

    if(!resolveParentPath(dirname, parentID, name))
        return false;

    Inode& parent = inodeTable->getInode(parentID);

    if(!parent.isDirectory)
        return false;

    int inodeID = directory->findEntry(parent.dataBlock, name.c_str());

    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(!inode.isDirectory)
        return false;

    if(inodeID == 0)
        return false;

    char buffer[Disk::BLOCK_SIZE]={0};


    if(!disk.readBlock(inode.dataBlock, buffer))
        return false;

    DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

    for(int i=0;i<Directory::DIRECTORYENTRY_NUM;i++)
    {
        if(entries[i].inodeID != -1)
            return false;
    }

    if(!directory->removeEntry(
        parent.dataBlock,
        name.c_str()))
        return false;

    if(!bitmap->freeBlock(inode.dataBlock))
        return false;

    if(!inodeTable->freeInode(inodeID))
        return false;

    inodeTable->save();

    return true;
}

void FileSystem::treeRecursive(int inodeID,int depth)
{
    Inode& inode = inodeTable->getInode(inodeID);

    if(!inode.isDirectory)
        return;

    char* buffer = cache->readBlock(inode.dataBlock);

    if (buffer == nullptr)
        return;

    DirectoryEntry* entries = reinterpret_cast<DirectoryEntry*>(buffer);

    for(int i=0;i<Directory::DIRECTORYENTRY_NUM;i++)
    {
        if(entries[i].inodeID == -1)
            continue;

        Inode& child = inodeTable->getInode(entries[i].inodeID);

        for(int j = 0; j < depth; j++)
            std::cout<<"    ";

        if(child.isDirectory)
        {
            std::cout<<"|-- " << entries[i].name <<"/" <<std::endl;
            treeRecursive(child.id,depth+1);
        }
        else
        {
            std::cout<<"|-- " <<entries[i].name <<std::endl;
        }
    }
}

bool FileSystem::stat(const char* path)
{
    int inodeID = getInodeByPath(path);

    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    std::cout << "inode:" << inode.id << std::endl;
    std::cout << "type:";

    if (inode.isDirectory)
        std::cout << "directory";
    else
        std::cout << "file";

    std::cout << std::endl;

    std::cout << "size:" << inode.fileSize << std::endl;
    std::cout << "permission:" << inode.permission << std::endl;

    if (!inode.isDirectory && inode.fileSize > 0)
    {
        std::cout << "index block:" << inode.dataBlock << std::endl;

        char buffer[Disk::BLOCK_SIZE] = {0};
        if (disk.readBlock(inode.dataBlock, buffer))
        {
            FileIndex* index = reinterpret_cast<FileIndex*>(buffer);
            std::cout << "data blocks:" << std::endl;
            for (int i = 0; i < BLOCK_SIZE / sizeof(int); i++)
            {
                if (index->blocks[i] != INVALID_BLOCK)
                    std::cout << "  " << index->blocks[i] << std::endl;
            }
        }
    }

    return true;
}

bool FileSystem::chmod(const char* filename,int permission)
{
    int inodeID=getInodeByPath(filename);

    if(inodeID==-1)
        return false;
        
    Inode& inode=inodeTable->getInode(inodeID);

    if(permission < 0 || permission > 777)
        return false;

    inode.permission=permission;

    return inodeTable->save();
}