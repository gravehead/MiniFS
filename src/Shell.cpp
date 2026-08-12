#include "Shell.h"

#include <iostream>
#include <sstream>

Shell::Shell(FileSystem* fs)
{
    this->fs = fs;
}

void Shell::run()
{
    std::string command;

    while (true)
    {
        std::cout << getPrompt();
        std::getline(std::cin, command);

        if (command == "exit")
            break;

        execute(command);
    }
}

void Shell::execute(const std::string& command)
{
    std::stringstream ss(command);
    std::string cmd;
    ss >> cmd;

    if (cmd.empty())
        return;

    if (cmd == "ls")
    {
        fs->ls();
    }
    else if (cmd == "pwd")
    {
        fs->pwd();
    }
    else if (cmd == "mkdir")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing dirname" << std::endl;
            return;
        }

        if (fs->mkdir(name.c_str()))
            std::cout << "mkdir success" << std::endl;
        else
            std::cout << "mkdir failed" << std::endl;
    }
    else if (cmd == "cd")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing path" << std::endl;
            return;
        }

        if (fs->cd(name.c_str()))
            std::cout << "cd success" << std::endl;
        else
            std::cout << "cd failed" << std::endl;
    }
    else if (cmd == "touch")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing filename" << std::endl;
            return;
        }

        if (fs->createFile(name.c_str()))
            std::cout << "create success" << std::endl;
        else
            std::cout << "create failed" << std::endl;
    }
    else if (cmd == "write")
    {
        std::string name;
        std::string data;

        ss >> name;
        std::getline(ss, data);

        // 去掉前导空格
        while (!data.empty() && data[0] == ' ')
            data.erase(0, 1);

        if (name.empty())
        {
            std::cout << "missing filename" << std::endl;
            return;
        }

        if (fs->writeFile(name.c_str(), data.c_str()))
            std::cout << "write success" << std::endl;
        else
            std::cout << "write failed" << std::endl;
    }
    else if (cmd == "cat")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing filename" << std::endl;
            return;
        }

        char* buffer = new char[1024*1024];

        if(fs->readFile(name.c_str(), buffer))
            std::cout << buffer << std::endl;
        else
            std::cout<<"cat failed"<<std::endl;


        delete[] buffer;
    }
    else if (cmd == "rm")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing filename" << std::endl;
            return;
        }

        if (fs->deleteFile(name.c_str()))
            std::cout << "delete success" << std::endl;
        else
            std::cout << "delete failed" << std::endl;
    }
    else if (cmd == "rmdir")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing dirname" << std::endl;
            return;
        }

        if (fs->rmdir(name.c_str()))
            std::cout << "rmdir success" << std::endl;
        else
            std::cout << "rmdir failed" << std::endl;
    }
    else if (cmd == "cache")
    {
        BufferCache* bc = fs->getBufferCache();
        int hits = bc->getHitCount();
        int misses = bc->getMissCount();
        int total = hits + misses;
        int rate = (total > 0) ? (hits * 100 / total) : 0;

        std::cout << "Buffer Cache:" << std::endl;
        std::cout << "  hits:  " << hits << std::endl;
        std::cout << "  misses:" << misses << std::endl;
        std::cout << "  total: " << total << std::endl;
        std::cout << "  hit rate: " << rate << "%" << std::endl;
    }
    else if (cmd == "unlink")
    {
        std::string name;
        ss >> name;

        if (name.empty())
        {
            std::cout << "missing filename" << std::endl;
            return;
        }

        // 只删目录项，不释放 inode（人为制造孤儿）
        int curID = fs->getCurrentDirectory();
        Inode& cur = fs->getInodeTable()->getInode(curID);
        int inodeID = fs->getDirectory()->findEntry(cur.dataBlock, name.c_str());

        if (inodeID == -1)
        {
            std::cout << "unlink failed: not found" << std::endl;
            return;
        }

        fs->getDirectory()->removeEntry(cur.dataBlock, name.c_str());
        std::cout << "unlink success (inode " << inodeID << " is now orphan)" << std::endl;
    }
    else if(cmd == "tree")
    {
        fs->tree();
    }
    else if(cmd == "stat")
    {
        std::string name;
        ss>>name;

        if(name.empty())
        {
            std::cout<<"missing path"<<std::endl;
            return;
        }

        if(!fs->stat(name.c_str()))
            std::cout<<"stat failed"<<std::endl;
    }
    else if(cmd=="help")
    {
        std::cout
        << "MiniFS commands:" << std::endl
        << "  ls                 list directory" << std::endl
        << "  tree               show directory tree" << std::endl
        << "  pwd                show current path" << std::endl
        << "  cd <path>          change directory" << std::endl
        << "  mkdir <name>       create directory" << std::endl
        << "  rmdir <name>       remove empty directory" << std::endl
        << "  touch <file>       create file" << std::endl
        << "  write <file> <data> write file" << std::endl
        << "  cat <file>         read file" << std::endl
        << "  rm <file>          delete file" << std::endl
        << "  stat <path>        show inode information" << std::endl
        << "  fsck               check filesystem consistency" << std::endl
        << "  help               show this message" << std::endl
        << "  exit               quit MiniFS"
        << std::endl;
    }
    else if(cmd=="chmod")
    {
        int mode;
        std::string name;

        ss>>mode>>name;

        if(name.empty())
        {
            std::cout<<"missing filename"<<std::endl;
            return;
        }

        if(fs->chmod(name.c_str(),mode))
            std::cout<<"chmod success"<<std::endl;
        else
            std::cout<<"chmod failed"<<std::endl;
    }
    else if(cmd=="fsck")
    {
        std::string arg;
        ss >> arg;

        Fsck checker(fs->getDisk(), fs->getBitmap(), fs->getInodeTable(), fs->getDirectory());

        if (arg == "-repair" || arg == "repair")
        {
            checker.repair();
        }
        else
        {
            checker.check();
        }
    }
    else
    {
        std::cout << "unknown command" << std::endl;
    }
}

std::string Shell::getPrompt()
{
    return "MiniFS:"  + fs->getCurrentPath() + "> ";
}