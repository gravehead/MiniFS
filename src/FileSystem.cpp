#include "FileSystem.h"

#include <iostream>
#include <sstream>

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
    // 分配数据块
    int blockID = bitmap->allocateBlock();

    if (blockID == -1)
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
    inode.dataBlock = blockID;
    inode.parent = parentDirectory;

    // 保存 inode
    if (!inodeTable->save())
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    // 添加目录项
    if (!directory->addEntry(currentBlock, fileName.c_str(), inodeID))
    {
        bitmap->freeBlock(blockID);
        inodeTable->freeInode(inodeID);
        inodeTable->save();
        return false;
    }

    return true;
}

bool FileSystem::writeFile(const char* filename,const char* data)
{
    int inodeID = getInodeByPath(filename);

    if(inodeID == -1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(inode.isDirectory)
        return false;

    int length = strlen(data);

    if(length > Disk::BLOCK_SIZE)
        return false;

    char buffer[Disk::BLOCK_SIZE]={0};

    memcpy(buffer,data,length);

    if(!disk.writeBlock(inode.dataBlock,buffer))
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

    if(!disk.readBlock(inode.dataBlock,buffer))
        return false;

    buffer[inode.fileSize]='\0';

    return true;
}

bool FileSystem::deleteFile(const char* filename)
{
    if(filename == nullptr)
        return false;

    int parentID;
    std::string name;

    if(!resolveParentPath(filename, parentID, name))
    return false;

    Inode& parent = inodeTable->getInode(parentID);

    if(!parent.isDirectory)
        return false;

    int inodeID = directory->findEntry( parent.dataBlock, name.c_str());

    if(inodeID==-1)
        return false;

    Inode& inode = inodeTable->getInode(inodeID);

    if(inode.isDirectory)
        return false;

    if(!directory->removeEntry(parent.dataBlock, name.c_str()))
        return false;

    if(!inodeTable->freeInode(inodeID))
    return false;

    if(!bitmap->freeBlock(inode.dataBlock))
        return false;

    inodeTable->save();

    return true;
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