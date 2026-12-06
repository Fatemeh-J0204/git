#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include "Directory.h"
#include "Commit.h"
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
    vector<FileSnapshot> snapshot() const;
    bool applySnapshot(const vector<FileSnapshot>& snapshot,
                       const vector<string>& trackedPaths,
                       const vector<string>& basePath);
    vector<string> pathParts(const string& path) const;
    vector<string> currentPathParts() const;
};

#endif
