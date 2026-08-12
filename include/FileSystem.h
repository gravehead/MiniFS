#pragma once

#include "Layout.h"
#include "Disk.h"
#include "SuperBlock.h"
#include "Bitmap.h"
#include "InodeTable.h"
#include "Directory.h"
#include "BufferCache.h"

#include <cstring>
#include <string>
#include <vector>

class FileSystem
{
private:
    Disk disk;

    BufferCache* cache = nullptr;
    SuperBlock* superBlock = nullptr;
    Bitmap* bitmap = nullptr;
    InodeTable* inodeTable = nullptr;
    Directory* directory = nullptr;

    int currentDirectory;

    void treeRecursive(int inodeID, int depth);

public:
    FileSystem();
    ~FileSystem();

    bool format();

    bool mount();

    bool create(const std::string& filename);
    bool open(const std::string& filename);
    bool createFile(const char* filename);
    bool writeFile(const char* filename, const char* data);
    bool readFile(const char* filename, char* buffer);
    bool deleteFile(const char* filename);
    bool rmdir(const char* dirname);

    bool ls();
    bool mkdir(const char* dirname);
    bool cd(const char* dirname);
    bool pwd();
    bool tree();
    bool stat(const char* path);
    
    std::string getCurrentPath();
    
    int resolvePath(const char* path);
    int getInodeByPath(const char* path);
    bool splitPath(const char* path, std::string& parent, std::string& name);
    bool resolveParentPath(const char* path, int& parentID, std::string& name);

    bool chmod(const char* filename,int permission);

    InodeTable* getInodeTable()
    {
        return inodeTable;
    }

    Bitmap* getBitmap()
    {
        return bitmap;
    }

    Directory* getDirectory()
    {
        return directory;
    }

    BufferCache* getBufferCache()
    {
        return cache;
    }

    int getCurrentDirectory()
    {
        return currentDirectory;
    }

    Disk* getDisk()
    {
        return &disk;
    }
};