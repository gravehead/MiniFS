#pragma once


class Disk;
class Bitmap;
class InodeTable;
class Directory;



class Fsck
{
private:
    Disk* disk;
    Bitmap* bitmap;
    InodeTable* inodeTable;
    Directory* directory;

    bool checkInode();
    bool checkBitmap();
    bool checkOrphanInode();
    bool checkDirectory();
    
    bool repairBitmap();
    bool repairOrphanInode();
    
    int findLostFound();
    int createLostFound();

public:
    Fsck(Disk* disk, Bitmap* bitmap, InodeTable* inodeTable, Directory* directory);

    bool check();
    bool repair();
};