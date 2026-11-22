#include "FileSystem.h"
#include <iostream>
#include <algorithm>

FileSystem::FileSystem() : root("/") {
    currentPath.clear();
}

bool FileSystem::isValidName(const string& name) const {
    if (name.empty() || name == "." || name == "..") return false;

    for (char c : name) {
        if (!((c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') ||
              c == '-' || c == '.' || c == '_')) {
            return false;
        }
    }

    return true;
}

Directory* FileSystem::getCurrentDirectory() {
    Directory* current = &root;

    for (const string& dirName : currentPath) {
        current = current->findSubdirectory(dirName);

        if (current == nullptr) return nullptr;
    }

    return current;
}

string FileSystem::pwd() const {
    string path = "/";

    for (const string& dirName : currentPath) {
        if (path != "/") path += "/";
        path += dirName;
    }

    return path;
}

bool FileSystem::mkdir(const string& dirName) {
    if (!isValidName(dirName)) return false;

    Directory* current = getCurrentDirectory();

    if (current == nullptr ||
        current->hasSubdirectory(dirName) ||
        current->hasFile(dirName)) {
        return false;
    }

    Directory newDirectory(dirName);
    current->addSubdirectory(newDirectory);

    return true;
}

bool FileSystem::cd(const string& path) {
    if (path.empty()) return false;

    vector<string> newPath;

    if (path[0] != '/') {
        newPath = currentPath;
    }

    size_t start = 0;

    while (start < path.length()) {
        size_t end = path.find('/', start);
        string part;

        if (end == string::npos) {
            part = path.substr(start);
            start = path.length();
        } else {
            part = path.substr(start, end - start);
            start = end + 1;
        }

        if (part.empty() || part == ".") continue;

        if (part == "..") {
            if (!newPath.empty()) {
                newPath.pop_back();
            }
        } else {
            if (!isValidName(part)) return false;
            newPath.push_back(part);
        }
    }

    Directory* current = &root;

    for (const string& dirName : newPath) {
        current = current->findSubdirectory(dirName);

        if (current == nullptr) return false;
    }

    currentPath = newPath;

    return true;
}

void FileSystem::ls() const {
    Directory* current =
        const_cast<FileSystem*>(this)->getCurrentDirectory();

    if (current == nullptr) return;

    vector<string> names;

    for (const File& file : current->getFiles()) {
        names.push_back(file.getName());
    }

    for (const Directory& dir : current->getSubdirectories()) {
        names.push_back(dir.getName());
    }

    sort(names.begin(), names.end());

    for (const string& name : names) {
        cout << name << endl;
    }
}

bool FileSystem::touch(const string& fileName) {
    if (!isValidName(fileName)) return false;

    Directory* current = getCurrentDirectory();

    if (current == nullptr) return false;

    // If the file already exists, do nothing.
    if (current->hasFile(fileName)) {
        return true;
    }

    // A directory with the same name is not allowed.
    if (current->hasSubdirectory(fileName)) {
        return false;
    }

    File newFile(fileName);
    current->addFile(newFile);

    return true;
}

bool FileSystem::echo(
    const string& text,
    const string& fileName,
    bool append
) {
    if (!isValidName(fileName)) return false;

    Directory* current = getCurrentDirectory();

    if (current == nullptr ||
        current->hasSubdirectory(fileName)) {
        return false;
    }

    File* targetFile = nullptr;

    for (File& file : current->getFiles()) {
        if (file.getName() == fileName) {
            targetFile = &file;
            break;
        }
    }

    if (targetFile == nullptr) {
        File newFile(fileName);
        current->addFile(newFile);
        targetFile = &current->getFiles().back();
    }

    if (append) {
        targetFile->append(text);
    } else {
        targetFile->overwrite(text);
    }

    return true;
}

bool FileSystem::cat(const string& fileName) const {Directory* current =
        const_cast<FileSystem*>(this)->getCurrentDirectory();

    if (current == nullptr) return false;

    for (const File& file : current->getFiles()) {
        if (file.getName() == fileName) {
            vector<string> lines = file.getLines();

            for (const string& line : lines) {
                cout << line << endl;
            }

            return true;
        }
    }

    return false;
}

bool FileSystem::rm(const string& fileName) {
    Directory* current = getCurrentDirectory();

    if (current == nullptr) return false;

    vector<File>& files = current->getFiles();

    for (size_t i = 0; i < files.size(); i++) {
        if (files[i].getName() == fileName) {
            files.erase(files.begin() + i);
            return true;
        }
    }

    return false;
}