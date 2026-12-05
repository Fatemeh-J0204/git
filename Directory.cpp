#include "Directory.h"

Directory::Directory(string dirName) {
    name = dirName;
}

string Directory::getName() const {
    return name;
}

void Directory::addFile(const File& file) {
    files.push_back(file);
}

void Directory::addSubdirectory(const Directory& directory) {
    subdirectories.push_back(directory);
}

bool Directory::hasFile(const string& fileName) const {
    for (const File& file : files) {
        if (file.getName() == fileName) {
            return true;
        }
    }
    return false;
}

bool Directory::hasSubdirectory(const string& dirName) const {
    for (const Directory& dir : subdirectories) {
        if (dir.getName() == dirName) {
            return true;
        }
    }
    return false;
}

Directory* Directory::findSubdirectory(const string& dirName) {
    for (Directory& dir : subdirectories) {
        if (dir.getName() == dirName) {
            return &dir;
        }
    }
    return nullptr;
}

vector<File>& Directory::getFiles() {
    return files;
}

vector<Directory>& Directory::getSubdirectories() {
    return subdirectories;
}
const vector<File>& Directory::getFiles() const { return files; }
const vector<Directory>& Directory::getSubdirectories() const { return subdirectories; }
bool Directory::removeFile(const string& fileName) {
    for (auto it = files.begin(); it != files.end(); ++it) if (it->getName() == fileName) { files.erase(it); return true; }
    return false;
}
