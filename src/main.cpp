#include <iostream>
#include <cstring>
#include <windows.h>

#include "Disk.h"
#include "SuperBlock.h"
#include "Bitmap.h"
#include "InodeTable.h"
#include "FileSystem.h"
#include "Directory.h"
#include "DirectoryEntry.h"
#include "FileIndex.h"
#include "Shell.h"


int main()
{
    FileSystem fs;

    if (!fs.open("disk.img"))
    {
        fs.create("disk.img");
        fs.open("disk.img");
    }

    if (!fs.mount())
    {
        fs.format();
        std::cout << "Format Success" << std::endl << std::endl;
    }

    Shell shell(&fs);
    shell.run();

    return 0;
}