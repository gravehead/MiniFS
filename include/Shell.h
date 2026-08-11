#pragma once

#include <string>

#include "FileSystem.h"
#include "Fsck.h"


class Shell
{
private:
    FileSystem* fs;

    void execute(const std::string& command);
    std::string getPrompt();

public:
    Shell(FileSystem* fs);

    void run();
};