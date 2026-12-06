#include "Repository.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>

// ---------------- Constructor ----------------

Repository::Repository()
{
    initialized = false;
    detachedHEAD = false;
    detachedCommitID = 0;

    userName = "";
    userEmail = "";

    nextCommitID = 1;
    currentBranch = "";
    mergeInProgress = false;
    mergeParentID = -1;
    conflictedFiles.clear();
}

// ---------------- Config ----------------

void Repository::setUserName(const std::string& name)
{
    userName = name;
}

void Repository::setUserEmail(const std::string& email)
{
    userEmail = email;
}

std::string Repository::getUserName() const
{
    return userName;
}

std::string Repository::getUserEmail() const
{
    return userEmail;
}

// ---------------- Init ----------------

void Repository::init()
{
    if (initialized)
    {
        std::cout << "Error: repository already exists.\n";
        return;
    }

    initialized = true;

    currentBranch = "main";
    detachedHEAD = false;
    detachedCommitID = 0;

    Branch mainBranch;
    mainBranch.name = "main";
    mainBranch.commitID = 0;

    branches.push_back(mainBranch);

    committedFiles.clear();

    staging.resetAll(committedFiles);

    std::cout << "Initialized empty Git repository\n";
}

bool Repository::isInitialized() const
{
    return initialized;
}

// ---------------- Find Branch ----------------

int Repository::findBranch(const std::string& name) const
{
    for (int i = 0; i < (int)branches.size(); i++)
    {
        if (branches[i].name == name)
            return i;
    }

    return -1;
}

// ---------------- Find Commit ----------------

int Repository::findCommit(int id) const
{
    for (int i = 0; i < (int)commits.size(); i++)
    {
        if (commits[i].getId() == id)
            return i;
    }

    return -1;
}

// ---------------- Add ----------------

void Repository::add(const std::string& path,
                     const Snapshot& workspace)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    staging.addFile(path, workspace);

    for (int i = 0; i < (int)conflictedFiles.size(); i++)
    {
        if (conflictedFiles[i] == path)
        {
            conflictedFiles.erase(conflictedFiles.begin() + i);
            break;
        }
    }

    std::cout << "File staged: " << path << std::endl;
}

void Repository::addAll(const Snapshot& workspace,
                        const std::string& currentDirectory)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }
    staging.addAll(workspace, committedFiles, currentDirectory);
    std::cout << "Files staged.\n";
}

// ---------------- Reset ----------------

void Repository::reset(const std::string& path)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    staging.resetFile(path, committedFiles);

    std::cout << "File unstaged: " << path << std::endl;
}

void Repository::resetAll()
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    staging.resetAll(committedFiles);

    std::cout << "Staging area reset.\n";
}

// ---------------- Commit ----------------

bool Repository::commit(const std::string& message,
                        const std::string& date)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return false;
    }

    if (userName.empty() || userEmail.empty())
    {
        std::cout << "Error: user config is incomplete.\n";
        return false;
    }

    if (message.empty())
    {
        std::cout << "Error: commit message is empty.\n";
        return false;
    }

    if (mergeInProgress && !conflictedFiles.empty())
    {
        std::cout << "Error: merge conflicts must be resolved first.\n";
        return false;
    }

    if (!mergeInProgress && !staging.hasChanges(committedFiles))
    {
        std::cout << "Error: nothing to commit.\n";
        return false;
    }

    std::vector<int> parents;

    int parentID = getCurrentCommitID();

    if (parentID != 0)
        parents.push_back(parentID);

    if (mergeInProgress &&
        mergeParentID != -1 &&
        mergeParentID != parentID)
    {
        parents.push_back(mergeParentID);
    }

    Snapshot newSnapshot = staging.getSnapshot();
     std::time_t now = std::time(nullptr);

std::stringstream dateStream;
    if (const std::tm* localTime = std::localtime(&now))
        dateStream << std::put_time(localTime, "%Y-%m-%d %H:%M:%S");
    else
        dateStream << "unknown";

    std::string currentDate = date.empty() ? dateStream.str() : date;
    Commit newCommit(
    nextCommitID,
    parents,
    message,
    userName,
    userEmail,
    currentDate,
    newSnapshot
);

    commits.push_back(newCommit);

    if (detachedHEAD)
    {
        detachedCommitID = nextCommitID;
    }
    else
    {
        int branchIndex = findBranch(currentBranch);

        if (branchIndex != -1)
            branches[branchIndex].commitID = nextCommitID;
    }

    committedFiles = newSnapshot;
    staging.resetAll(committedFiles);

    std::cout << "[" << (detachedHEAD ? "HEAD" : currentBranch)
              << " " << nextCommitID
              << "] " << message << std::endl;

    nextCommitID++;

    mergeInProgress = false;
    mergeParentID = -1;
    conflictedFiles.clear();

    return true;
}

// ---------------- Branch ----------------

void Repository::showBranches() const
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    std::vector<std::string> names;
    for (const Branch& branch : branches) names.push_back(branch.name);
    std::sort(names.begin(), names.end());
    for (const std::string& name : names)
    {
        if (!detachedHEAD && name == currentBranch)
            std::cout << "* ";
        else
            std::cout << "  ";

        std::cout << name << std::endl;
    }
}

void Repository::createBranch(const std::string& branchName)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    bool validName = !branchName.empty();
    bool numericOnly = validName;
    for (unsigned char c : branchName)
    {
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_'))
            validName = false;
        if (c < '0' || c > '9') numericOnly = false;
    }
    if (!validName || numericOnly)
    {
        std::cout << "Error: invalid branch name.\n";
        return;
    }

    if (findBranch(branchName) != -1)
    {
        std::cout << "Error: branch already exists.\n";
        return;
    }

    if (getCurrentCommitID() == 0)
    {
        std::cout << "Error: cannot create branch before first commit.\n";
        return;
    }

    Branch newBranch;

    newBranch.name = branchName;
    newBranch.commitID = getCurrentCommitID();

    branches.push_back(newBranch);

    std::cout << "Branch created: "
              << branchName << std::endl;
}

void Repository::deleteBranch(const std::string& branchName)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    if (branchName == currentBranch)
    {
        std::cout << "Error: cannot delete current branch.\n";
        return;
    }

    int index = findBranch(branchName);

    if (index == -1)
    {
        std::cout << "Error: branch not found.\n";
        return;
    }

    branches.erase(branches.begin() + index);

    std::cout << "Branch deleted: "
              << branchName << std::endl;
}

// ---------------- Repository Info ----------------

std::string Repository::getCurrentBranch() const
{
    return currentBranch;
}

int Repository::getCurrentCommitID() const
{
    if (detachedHEAD)
        return detachedCommitID;

    int index = findBranch(currentBranch);

    if (index == -1)
        return 0;

    return branches[index].commitID;
}

Staging& Repository::getStaging()
{
    return staging;
}

const Snapshot& Repository::getCommittedFiles() const
{
    return committedFiles;
}

const std::vector<Commit>& Repository::getCommits() const
{
    return commits;
} 
void Repository::log() const
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    if (commits.empty())
    {
        std::cout << "No commits yet.\n";
        return;
    }

    for (int i = (int)commits.size() - 1; i >= 0; i--)
    {
        std::cout << "--------------------------\n";

        std::cout << "Commit: "
                  << commits[i].getId() << std::endl;

        std::cout << "Author: "
                  << commits[i].getAuthor()
                  << " <"
                  << commits[i].getEmail()
                  << ">" << std::endl;

        std::cout << "Date: "
                  << commits[i].getDate() << std::endl;

        std::cout << "Message: "
                  << commits[i].getMessage() << std::endl;
    }

    std::cout << "--------------------------\n";
}
void Repository::status(const Snapshot& workspace) const
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return;
    }

    if (detachedHEAD)
{
    std::cout << "HEAD detached at "
              << detachedCommitID << std::endl;
}
else
{
    std::cout << "On branch "
              << currentBranch << std::endl;
}

    bool hasStaged = false, hasUnstaged = false, hasUntracked = false;
    const Snapshot& staged = staging.getSnapshot();
    std::vector<std::string> paths;
    auto addPaths = [&](const Snapshot& snapshot) {
        for (const FileSnapshot& file : snapshot) {
            if (std::find(paths.begin(), paths.end(), file.path) == paths.end())
                paths.push_back(file.path);
        }
    };
    addPaths(committedFiles); addPaths(staged); addPaths(workspace);
    auto lookup = [](const Snapshot& snapshot, const std::string& path) -> const FileSnapshot* {
        for (const FileSnapshot& file : snapshot) if (file.path == path) return &file;
        return nullptr;
    };
    for (const std::string& path : paths) {
        const FileSnapshot* committed = lookup(committedFiles, path);
        const FileSnapshot* stagedFile = lookup(staged, path);
        const FileSnapshot* workFile = lookup(workspace, path);
        bool stagedChanged = (committed == nullptr) != (stagedFile == nullptr) ||
            (committed && stagedFile && committed->content != stagedFile->content);
        bool unstagedChanged = (stagedFile == nullptr) != (workFile == nullptr) ||
            (stagedFile && workFile && stagedFile->content != workFile->content);
        if (stagedChanged) {
            std::cout << (stagedFile ? (committed ? "Modified file staged: " : "New file staged: ") : "Deleted file staged: ") << path << '\n';
            hasStaged = true;
        }
        if (unstagedChanged) {
            if (!committed && !stagedFile && workFile) {
                std::cout << "Untracked file: " << path << '\n'; hasUntracked = true;
            } else {
                std::cout << (workFile ? "Modified but not staged: " : "Deleted but not staged: ") << path << '\n';
                hasUnstaged = true;
            }
        }
    }

    if (!hasStaged && !hasUnstaged && !hasUntracked)
    {
        std::cout << "Working tree clean.\n";
    }
}
bool Repository::checkout(const std::string& target,
                          Snapshot& workspace)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return false;
    }
        if (mergeInProgress)
    {
        std::cout << "Error: cannot checkout while a merge is in progress.\n";
        return false;
    }

    // 1. بررسی تغییرات Staging
    if (staging.hasChanges(committedFiles))
    {
        std::cout << "Error: you have staged changes.\n";
        return false;
    }

    // 2. بررسی تغییرات Workspace
    for (int i = 0; i < (int)committedFiles.size(); i++)
    {
        bool found = false;

        for (int j = 0; j < (int)workspace.size(); j++)
        {
            if (workspace[j].path == committedFiles[i].path)
            {
                found = true;

                if (workspace[j].content != committedFiles[i].content)
                {
                    std::cout << "Error: you have modified files.\n";
                    return false;
                }

                break;
            }
        }

        if (!found)
        {
            std::cout << "Error: you have deleted files.\n";
            return false;
        }
    }

    // 3. پیدا کردن مقصد
    Snapshot targetSnapshot;
    int targetCommitID = -1;
    int branchIndex = findBranch(target);

    bool targetIsBranch = (branchIndex != -1);

    if (targetIsBranch && !detachedHEAD && target == currentBranch)
    {
        std::cout << "Already on '" << target << "'.\n";
        return true;
    }

    if (targetIsBranch)
    {
        targetCommitID = branches[branchIndex].commitID;
    }
    else
    {
        // جستجوی مقصد به عنوان Commit ID
        for (int i = 0; i < (int)commits.size(); i++)
        {
            if (std::to_string(commits[i].getId()) == target)
            {
                targetCommitID = commits[i].getId();
                break;
            }
        }

        if (targetCommitID == -1)
        {
            std::cout << "Error: branch or commit not found.\n";
            return false;
        }
    }

    // 4. دریافت Snapshot مقصد
    if (targetCommitID != 0)
    {
        int commitIndex = findCommit(targetCommitID);

        if (commitIndex == -1)
        {
            std::cout << "Error: target commit not found.\n";
            return false;
        }

        targetSnapshot = commits[commitIndex].getSnapshot();
    }

    // 5. بررسی برخورد فایل‌های Untracked
    for (int i = 0; i < (int)workspace.size(); i++)
    {
        bool tracked = false;

        for (int j = 0; j < (int)committedFiles.size(); j++)
        {
            if (workspace[i].path == committedFiles[j].path)
            {
                tracked = true;
                break;
            }
        }

        if (!tracked)
        {
            for (int j = 0; j < (int)targetSnapshot.size(); j++)
            {
                if (workspace[i].path == targetSnapshot[j].path)
                {
                    std::cout << "Error: untracked file would be overwritten: "
                              << workspace[i].path << std::endl;
                    return false;
                }
            }
        }
    }

    // 6. به‌روزرسانی Workspace و Staging
    workspace = targetSnapshot;
    committedFiles = targetSnapshot;
    staging.resetAll(targetSnapshot);

    // 7. تنظیم HEAD
    if (targetIsBranch)
    {
        currentBranch = target;
        detachedHEAD = false;
        detachedCommitID = 0;

        std::cout << "Switched to branch '"
                  << target << "'\n";
    }
    else
    {
        detachedHEAD = true;
        detachedCommitID = targetCommitID;

        std::cout << "HEAD is now at "
                  << targetCommitID << '\n';
    }

    return true;
}
void Repository::diff(const std::string& path,
                      const Snapshot& workspace)
{
    // بررسی مقداردهی اولیه مخزن
    if (!initialized)
    {
        throw std::runtime_error("Repository is not initialized");
    }

    // پیدا کردن فایل در Staging
    const Snapshot& stagedFiles = staging.getSnapshot();

    int stagedIndex = -1;

    for (int i = 0; i < (int)stagedFiles.size(); i++)
    {
        if (stagedFiles[i].path == path)
        {
            stagedIndex = i;
            break;
        }
    }

    if (stagedIndex == -1)
    {
        throw std::runtime_error("File is not staged");
    }

    // پیدا کردن فایل در Workspace
    int workspaceIndex = -1;

    for (int i = 0; i < (int)workspace.size(); i++)
    {
        if (workspace[i].path == path)
        {
            workspaceIndex = i;
            break;
        }
    }

    if (workspaceIndex == -1)
    {
        throw std::runtime_error("File does not exist in workspace");
    }

    // گرفتن محتوای دو نسخه فایل
    const std::vector<std::string>& oldContent =
        stagedFiles[stagedIndex].content;

    const std::vector<std::string>& newContent =
        workspace[workspaceIndex].content;

    // مقایسه خط به خط
    int maxLines = std::max(
        oldContent.size(),
        newContent.size()
    );

    for (int i = 0; i < maxLines; i++)
    {
        bool oldExists = (i < (int)oldContent.size());
        bool newExists = (i < (int)newContent.size());

        // بررسی تفاوت خطوط
        if (oldExists && newExists)
        {
            if (oldContent[i] == newContent[i])
            {
                continue;
            }
        }

        // نمایش شماره خط
        std::cout << "Line " << i + 1 << ":\n";

        // نمایش خط قدیمی
        if (oldExists)
        {
            std::cout << "- " << oldContent[i] << "\n";
        }

        // نمایش خط جدید
        if (newExists)
        {
            std::cout << "+ " << newContent[i] << "\n";
        }
    }
}
bool Repository::merge(const std::string& branchName,
                       Snapshot& workspace)
{
    if (!initialized)
    {
        std::cout << "Error: repository not initialized.\n";
        return false;
    }

    if (mergeInProgress)
    {
        std::cout << "Error: another merge is already in progress.\n";
        return false;
    }

    if (detachedHEAD)
    {
        std::cout << "Error: cannot merge in detached HEAD state.\n";
        return false;
    }

    int targetBranchIndex = findBranch(branchName);

    if (targetBranchIndex == -1)
    {
        std::cout << "Error: branch not found.\n";
        return false;
    }

    int currentID = getCurrentCommitID();
    int targetID = branches[targetBranchIndex].commitID;

    if (currentID == targetID)
    {
        std::cout << "Already up to date.\n";
        return true;
    }

    // بررسی تغییرات Staging
    if (staging.hasChanges(committedFiles))
    {
        std::cout << "Error: you have staged changes.\n";
        return false;
    }

    // بررسی تغییرات ثبت‌نشده Workspace
    for (int i = 0; i < (int)committedFiles.size(); i++)
    {
        bool found = false;

        for (int j = 0; j < (int)workspace.size(); j++)
        {
            if (workspace[j].path == committedFiles[i].path)
            {
                found = true;

                if (workspace[j].content != committedFiles[i].content)
                {
                    std::cout << "Error: you have modified files.\n";
                    return false;
                }

                break;
            }
        }

        if (!found)
        {
            std::cout << "Error: you have deleted files.\n";
            return false;
        }
    }

    // دریافت Snapshot یک Commit
    auto getSnapshot = [&](int commitID) -> Snapshot
    {
        if (commitID == 0)
            return Snapshot();

        int index = findCommit(commitID);

        if (index == -1)
            return Snapshot();

        return commits[index].getSnapshot();
    };

    // بررسی اینکه یک Commit جدّ Commit دیگر است یا نه
    auto isAncestor = [&](int ancestorID, int descendantID) -> bool
    {
        if (ancestorID == 0)
            return true;

        std::vector<int> pending;
        std::vector<int> visited;

        pending.push_back(descendantID);
        std::vector<int> targetVisited;

        while (!pending.empty())
        {
            int id = pending.back();
            pending.pop_back();

            if (id == ancestorID)
                return true;

         bool alreadyChecked = false;

        for (int i = 0; i < (int)targetVisited.size(); i++)
        {
            if (targetVisited[i] == id)
            {
                alreadyChecked = true;
                break;
            }
        }

        if (alreadyChecked || id == 0)
            continue;

        targetVisited.push_back(id);

            int index = findCommit(id);

            if (index == -1)
                continue;

            const std::vector<int>& parents =
                commits[index].getParentIds();

            for (int i = 0; i < (int)parents.size(); i++)
                pending.push_back(parents[i]);
        }

        return false;
    };

    // بررسی Fast-forward
    if (isAncestor(currentID, targetID))
    {
        Snapshot targetSnapshot = getSnapshot(targetID);

        // بررسی برخورد فایل‌های Untracked
        for (int i = 0; i < (int)workspace.size(); i++)
        {
            bool tracked = false;

            for (int j = 0; j < (int)committedFiles.size(); j++)
            {
                if (workspace[i].path == committedFiles[j].path)
                {
                    tracked = true;
                    break;
                }
            }

            if (!tracked)
            {
                for (int j = 0; j < (int)targetSnapshot.size(); j++)
                {
                    if (workspace[i].path == targetSnapshot[j].path)
                    {
                        std::cout
                            << "Error: untracked file would be overwritten: "
                            << workspace[i].path << std::endl;

                        return false;
                    }
                }
            }
        }

        branches[findBranch(currentBranch)].commitID = targetID;

        workspace = targetSnapshot;
        committedFiles = targetSnapshot;
        staging.resetAll(targetSnapshot);

        std::cout << "Fast-forward\n";
        return true;
    }

    // بررسی Already up to date
    if (isAncestor(targetID, currentID))
    {
        std::cout << "Already up to date.\n";
        return true;
    }

    // پیدا کردن آخرین نیای مشترک
    std::vector<int> currentAncestors;
    std::vector<int> pending;

    pending.push_back(currentID);

    while (!pending.empty())
    {
        int id = pending.back();
        pending.pop_back();

        bool visited = false;

        for (int i = 0; i < (int)currentAncestors.size(); i++)
        {
            if (currentAncestors[i] == id)
            {
                visited = true;
                break;
            }
        }

        if (visited || id == 0)
            continue;

        currentAncestors.push_back(id);

        int index = findCommit(id);

        if (index != -1)
        {
            const std::vector<int>& parents =
                commits[index].getParentIds();

            for (int i = 0; i < (int)parents.size(); i++)
                pending.push_back(parents[i]);
        }
    }

    int commonAncestor = 0;
    pending.clear();
    pending.push_back(targetID);
    std::vector<int> targetVisited;

    while (!pending.empty())
    {
        int id = pending.back();
        pending.pop_back();

        for (int i = 0; i < (int)currentAncestors.size(); i++)
        {
            if (currentAncestors[i] == id)
            {
                commonAncestor = id;
                break;
            }
        }

        if (commonAncestor != 0)
            break;

 // جلوگیری از تکرار در مسیر شاخه مقصد
bool alreadyChecked = false;

for (int i = 0; i < (int)targetVisited.size(); i++)
{
    if (targetVisited[i] == id)
    {
        alreadyChecked = true;
        break;
    }
}

if (alreadyChecked || id == 0)
    continue;

 targetVisited.push_back(id);

        int index = findCommit(id);

        if (index != -1)
        {
            const std::vector<int>& parents =
                commits[index].getParentIds();

            for (int i = 0; i < (int)parents.size(); i++)
                pending.push_back(parents[i]);
        }
    }

    Snapshot baseSnapshot = getSnapshot(commonAncestor);
    Snapshot currentSnapshot = getSnapshot(currentID);
    Snapshot targetSnapshot = getSnapshot(targetID);

    // پیدا کردن فایل در Snapshot
    auto findFileIndex = [](const Snapshot& snapshot,
                            const std::string& path) -> int
    {
        for (int i = 0; i < (int)snapshot.size(); i++)
        {
            if (snapshot[i].path == path)
                return i;
        }

        return -1;
    };

    // ساخت فهرست همه فایل‌ها
    std::vector<std::string> allPaths;

    auto addPaths = [&](const Snapshot& snapshot)
    {
        for (int i = 0; i < (int)snapshot.size(); i++)
        {
            bool exists = false;

            for (int j = 0; j < (int)allPaths.size(); j++)
            {
                if (allPaths[j] == snapshot[i].path)
                {
                    exists = true;
                    break;
                }
            }

            if (!exists)
                allPaths.push_back(snapshot[i].path);
        }
    };

    addPaths(baseSnapshot);
    addPaths(currentSnapshot);
    addPaths(targetSnapshot);

    Snapshot mergedSnapshot;
    std::vector<std::string> newConflicts;

    for (int i = 0; i < (int)allPaths.size(); i++)
    {
        const std::string& path = allPaths[i];

        int baseIndex = findFileIndex(baseSnapshot, path);
        int currentIndex = findFileIndex(currentSnapshot, path);
        int targetIndex = findFileIndex(targetSnapshot, path);

        bool inBase = baseIndex != -1;
        bool inCurrent = currentIndex != -1;
        bool inTarget = targetIndex != -1;

        // فایل در هر دو شاخه وجود ندارد
        if (!inCurrent && !inTarget)
            continue;

        // فایل فقط در شاخه مقصد اضافه شده
        if (!inBase && !inCurrent && inTarget)
        {
            mergedSnapshot.push_back(targetSnapshot[targetIndex]);
            continue;
        }

        // فایل فقط در شاخه فعلی اضافه شده
        if (!inBase && inCurrent && !inTarget)
        {
            mergedSnapshot.push_back(currentSnapshot[currentIndex]);
            continue;
        }

        // فایل در هر دو شاخه اضافه شده است
        if (!inBase && inCurrent && inTarget)
        {
            if (currentSnapshot[currentIndex].content ==
                targetSnapshot[targetIndex].content)
            {
                mergedSnapshot.push_back(currentSnapshot[currentIndex]);
            }
            else
            {
                FileSnapshot conflictFile =
                    currentSnapshot[currentIndex];

                conflictFile.content.clear();

                conflictFile.content.push_back("<<<<<<< HEAD");

                for (int j = 0;
                     j < (int)currentSnapshot[currentIndex].content.size();
                     j++)
                {
                    conflictFile.content.push_back(
                        currentSnapshot[currentIndex].content[j]
                    );
                }

                conflictFile.content.push_back("=======");

                for (int j = 0;
                     j < (int)targetSnapshot[targetIndex].content.size();
                     j++)
                {
                    conflictFile.content.push_back(
                        targetSnapshot[targetIndex].content[j]
                    );
                }

                conflictFile.content.push_back(
                    ">>>>>>> " + branchName
                );

                mergedSnapshot.push_back(conflictFile);
                newConflicts.push_back(path);

                std::cout
                    << "CONFLICT (add/add): "
                    << path << std::endl;
            }

            continue;
        }

        // فایل در شاخه فعلی حذف شده اما در مقصد تغییر کرده است
        if (inBase && !inCurrent && inTarget)
        {
            if (baseSnapshot[baseIndex].content ==
                targetSnapshot[targetIndex].content)
            {
                continue;
            }

            mergedSnapshot.push_back(targetSnapshot[targetIndex]);
            newConflicts.push_back(path);

            std::cout
                << "CONFLICT (modify/delete): "
                << path << std::endl;

            continue;
        }

        // فایل در مقصد حذف شده اما در شاخه فعلی تغییر کرده است
        if (inBase && inCurrent && !inTarget)
        {
            if (baseSnapshot[baseIndex].content ==
                currentSnapshot[currentIndex].content)
            {
                continue;
            }

            mergedSnapshot.push_back(currentSnapshot[currentIndex]);
            newConflicts.push_back(path);

            std::cout
                << "CONFLICT (modify/delete): "
                << path << std::endl;

            continue;
        }

        // فایل در هر سه Snapshot وجود دارد
        if (inBase && inCurrent && inTarget)
        {
            const std::vector<std::string>& base =
                baseSnapshot[baseIndex].content;

            const std::vector<std::string>& current =
                currentSnapshot[currentIndex].content;

            const std::vector<std::string>& target =
                targetSnapshot[targetIndex].content;

            bool currentChanged = (current != base);
            bool targetChanged = (target != base);

            if (!currentChanged && !targetChanged)
            {
                mergedSnapshot.push_back(currentSnapshot[currentIndex]);
                continue;
            }

            if (!currentChanged)
            {
                mergedSnapshot.push_back(targetSnapshot[targetIndex]);
                continue;
            }

            if (!targetChanged)
            {
                mergedSnapshot.push_back(currentSnapshot[currentIndex]);
                continue;
            }

            if (current == target)
            {
                mergedSnapshot.push_back(currentSnapshot[currentIndex]);
                continue;
            }

            FileSnapshot result;
            result.path = path;

            int maxLines = std::max(
                current.size(),
                target.size()
            );

            bool hasConflict = false;

            for (int line = 0; line < maxLines; line++)
            {
                bool currentExists = line < (int)current.size();
                bool targetExists = line < (int)target.size();
                bool baseExists = line < (int)base.size();

                std::string baseLine =
                    baseExists ? base[line] : "";

                std::string currentLine =
                    currentExists ? current[line] : "";

                std::string targetLine =
                    targetExists ? target[line] : "";

                bool currentLineChanged =
                    (currentExists != baseExists) ||
                    (currentExists && baseExists &&
                     currentLine != baseLine);

                bool targetLineChanged =
                    (targetExists != baseExists) ||
                    (targetExists && baseExists &&
                     targetLine != baseLine);

                if (!currentLineChanged && !targetLineChanged)
                {
                    if (currentExists)
                        result.content.push_back(currentLine);
                }
                else if (currentLineChanged && !targetLineChanged)
                {
                    if (currentExists)
                        result.content.push_back(currentLine);
                }
                else if (!currentLineChanged && targetLineChanged)
                {
                    if (targetExists)
                        result.content.push_back(targetLine);
                }
                else if (currentExists && targetExists &&
                         currentLine == targetLine)
                {
                    result.content.push_back(currentLine);
                }
                else
                {
                    hasConflict = true;

                    result.content.push_back("<<<<<<< HEAD");

                    if (currentExists)
                        result.content.push_back(currentLine);

                    result.content.push_back("=======");

                    if (targetExists)
                        result.content.push_back(targetLine);

                    result.content.push_back(
                        ">>>>>>> " + branchName
                    );
                }
            }

            mergedSnapshot.push_back(result);

            if (hasConflict)
            {
                newConflicts.push_back(path);

                std::cout
                    << "CONFLICT (content): Merge conflict in "
                    << path << std::endl;
            }
        }
    }

    // بررسی برخورد فایل‌های Untracked
    for (int i = 0; i < (int)workspace.size(); i++)
    {
        bool tracked = false;

        for (int j = 0; j < (int)committedFiles.size(); j++)
        {
            if (workspace[i].path == committedFiles[j].path)
            {
                tracked = true;
                break;
            }
        }

        if (!tracked)
        {
            for (int j = 0; j < (int)targetSnapshot.size(); j++)
            {
                if (workspace[i].path == targetSnapshot[j].path)
                {
                    std::cout
                        << "Error: untracked file would be overwritten: "
                        << workspace[i].path << std::endl;

                    return false;
                }
            }
        }
    }

    // شروع Merge
    workspace = mergedSnapshot;

    // فایل‌های conflict نباید وارد Staging شوند
    Snapshot stagedSnapshot;

    for (int i = 0; i < (int)mergedSnapshot.size(); i++)
    {
        bool isConflict = false;

        for (int j = 0; j < (int)newConflicts.size(); j++)
        {
            if (mergedSnapshot[i].path == newConflicts[j])
            {
                isConflict = true;
                break;
            }
        }

        if (!isConflict)
            stagedSnapshot.push_back(mergedSnapshot[i]);
    }

    staging.resetAll(stagedSnapshot);

    mergeInProgress = true;
    mergeParentID = targetID;
    conflictedFiles = newConflicts;

    if (!conflictedFiles.empty())
    {
        std::cout
            << "Automatic merge failed; fix conflicts and then commit the result.\n";

        return true;
    }

    std::string mergeMessage =
        "Merge branch '" + branchName +
        "' into " + currentBranch;

    std::cout << "Merge successful. Creating merge commit...\n";

    return commit(mergeMessage, "merge");
}
