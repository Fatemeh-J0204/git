#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include "Directory.h"
#include <string>
#include <vector>

using namespace std;

class FileSystem {
private:
    Directory root;
    vector<string> currentPath;

    Directory* getCurrentDirectory();
    bool isValidName(const string& name) const;

public:
    FileSystem();

    string pwd() const;

    bool mkdir(const string& dirName);
    bool cd(const string& path);
    void ls() const;
    bool touch(const string& fileName);

    bool echo(const string& text, const string& fileName, bool append);
    bool cat(const string& fileName) const;
    bool rm(const string& fileName);
};

#endif