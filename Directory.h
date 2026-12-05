#ifndef DIRECTORY_H
#define DIRECTORY_H

#include <string>
#include <vector>
#include "File.h"

using namespace std;

class Directory {
private:
    string name;
    vector<File> files;
    vector<Directory> subdirectories;

public:
    Directory(string dirName);

    string getName() const;

    void addFile(const File& file);
    void addSubdirectory(const Directory& directory);

    bool hasFile(const string& fileName) const;
    bool hasSubdirectory(const string& dirName) const;

    Directory* findSubdirectory(const string& dirName);

    vector<File>& getFiles();
    vector<Directory>& getSubdirectories();
    const vector<File>& getFiles() const;
    const vector<Directory>& getSubdirectories() const;
    bool removeFile(const string& fileName);
};

#endif
