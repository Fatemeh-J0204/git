#include "FileSystem.h"
#include <iostream>
#include <algorithm>
#include <sstream>

static void collectSnapshot(const Directory& dir, const string& prefix,
                            Snapshot& out) {
    for (const File& f : dir.getFiles()) out.push_back(FileSnapshot{prefix.empty() ? f.getName() : prefix + "/" + f.getName(), f.getLines()});
    for (const Directory& child : dir.getSubdirectories()) collectSnapshot(child, prefix.empty() ? child.getName() : prefix + "/" + child.getName(), out);
}

Snapshot FileSystem::snapshot() const { Snapshot out; collectSnapshot(root, "", out); return out; }
vector<string> FileSystem::currentPathParts() const { return currentPath; }
vector<string> FileSystem::pathParts(const string& path) const {
    vector<string> parts = path.empty() || path[0] == '/' ? vector<string>() : currentPath;
    stringstream ss(path); string part;
    while (getline(ss, part, '/')) {
        if (part.empty() || part == ".") continue;
        if (part == "..") { if (!parts.empty()) parts.pop_back(); }
        else parts.push_back(part);
    }
    return parts;
}

bool FileSystem::applySnapshot(const Snapshot& files,
                              const vector<string>& trackedPaths,
                              const vector<string>& basePath) {
    auto repoRelativeParts = [](const string& path) {
        vector<string> parts; stringstream ss(path); string part;
        while (getline(ss, part, '/')) if (!part.empty()) parts.push_back(part);
        return parts;
    };
    auto locate = [&](const vector<string>& parts, Directory*& parent, string& name) -> File* {
        if (parts.empty()) return nullptr;
        parent = &root;
        for (const string& part : basePath) { parent = parent->findSubdirectory(part); if (!parent) return nullptr; }
        for (size_t i = 0; i + 1 < parts.size(); ++i) { parent = parent->findSubdirectory(parts[i]); if (!parent) return nullptr; }
        name = parts.back();
        for (File& f : parent->getFiles()) if (f.getName() == name) return &f;
        return nullptr;
    };
    for (const string& path : trackedPaths) {
        vector<string> parts = repoRelativeParts(path); Directory* parent = nullptr; string name;
        File* f = locate(parts, parent, name); if (!parent) continue;
        const FileSnapshot* target = nullptr;
        for (const FileSnapshot& candidate : files) if (candidate.path == path) { target = &candidate; break; }
        if (!target) parent->removeFile(name);
        else if (f) f->setLines(target->content);
    }
    for (const FileSnapshot& entry : files) {
        vector<string> parts = repoRelativeParts(entry.path); Directory* parent = nullptr; string name;
        File* f = locate(parts, parent, name);
        if (f) { f->setLines(entry.content); continue; }
        if (!parent) {
            parent = &root;
            for (const string& part : basePath) { parent = parent->findSubdirectory(part); if (!parent) return false; }
            for (size_t i = 0; i + 1 < parts.size(); ++i) {
                Directory* child = parent->findSubdirectory(parts[i]);
                if (!child) { if (parent->hasFile(parts[i])) return false; parent->addSubdirectory(Directory(parts[i])); child = parent->findSubdirectory(parts[i]); }
                parent = child;
            }
            if (parts.empty()) return false;
            name = parts.back();
        }
        if (parent->hasSubdirectory(name)) return false;
        File newFile(name); newFile.setLines(entry.content); parent->addFile(newFile);
    }
    return true;
}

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
