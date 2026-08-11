#pragma once

#include <string>

#include "FileSystem.h"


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