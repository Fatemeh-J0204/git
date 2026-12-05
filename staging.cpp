#include "staging.h"

Staging::Staging()
{
    stagedFiles.clear();
}

int Staging::findFile(const std::string& path) const
{
    for (int i = 0; i < (int)stagedFiles.size(); i++)
    {
        if (stagedFiles[i].path == path)
            return i;
    }

    return -1;
}

void Staging::addFile(const std::string& path,
                      const Snapshot& workspace)
{
    int workspaceIndex = -1;

    for (int i = 0; i < (int)workspace.size(); i++)
    {
        if (workspace[i].path == path)
        {
            workspaceIndex = i;
            break;
        }
    }

    int stagedIndex = findFile(path);

    if (workspaceIndex != -1)
    {
        if (stagedIndex == -1)
        {
            stagedFiles.push_back(workspace[workspaceIndex]);
        }
        else
        {
            stagedFiles[stagedIndex] = workspace[workspaceIndex];
        }
    }
    else
    {
        if (stagedIndex != -1)
        {
            stagedFiles.erase(stagedFiles.begin() + stagedIndex);
        }
    }
}

void Staging::addAll(const Snapshot& workspace,
                     const Snapshot& committed,
                     const std::string& currentDirectory)
{
    std::string directory = currentDirectory;

    if (directory == "/" || directory == ".")
        directory = "";

    if (!directory.empty() &&
        directory[directory.size() - 1] != '/')
    {
        directory += "/";
    }

    for (int i = 0; i < (int)workspace.size(); i++)
    {
        const std::string& path = workspace[i].path;

        bool insideDirectory = directory.empty();

        if (!directory.empty() &&
            path.find(directory) == 0)
        {
            insideDirectory = true;
        }

        if (insideDirectory)
        {
            int index = findFile(path);

            if (index == -1)
                stagedFiles.push_back(workspace[i]);
            else
                stagedFiles[index] = workspace[i];
        }
    }

    for (int i = 0; i < (int)committed.size(); i++)
    {
        const std::string& path = committed[i].path;

        bool insideDirectory = directory.empty();

        if (!directory.empty() &&
            path.find(directory) == 0)
        {
            insideDirectory = true;
        }

        if (insideDirectory)
        {
            bool exists = false;

            for (int j = 0; j < (int)workspace.size(); j++)
            {
                if (workspace[j].path == path)
                {
                    exists = true;
                    break;
                }
            }

            if (!exists)
            {
                int index = findFile(path);

                if (index != -1)
                {
                    stagedFiles.erase(
                        stagedFiles.begin() + index
                    );
                }
            }
        }
    }
}

void Staging::resetFile(const std::string& path,
                        const Snapshot& committed)
{
    int committedIndex = -1;

    for (int i = 0; i < (int)committed.size(); i++)
    {
        if (committed[i].path == path)
        {
            committedIndex = i;
            break;
        }
    }

    int stagedIndex = findFile(path);

    if (committedIndex != -1)
    {
        if (stagedIndex == -1)
            stagedFiles.push_back(committed[committedIndex]);
        else
            stagedFiles[stagedIndex] = committed[committedIndex];
    }
    else
    {
        if (stagedIndex != -1)
        {
            stagedFiles.erase(
                stagedFiles.begin() + stagedIndex
            );
        }
    }
}

void Staging::resetAll(const Snapshot& committed)
{
    stagedFiles = committed;
}

const Snapshot& Staging::getSnapshot() const
{
    return stagedFiles;
}

bool Staging::hasChanges(const Snapshot& committed) const
{
    if (stagedFiles.size() != committed.size())
        return true;

    for (int i = 0; i < (int)stagedFiles.size(); i++)
    {
        int index = -1;

        for (int j = 0; j < (int)committed.size(); j++)
        {
            if (stagedFiles[i].path == committed[j].path)
            {
                index = j;
                break;
            }
        }

        if (index == -1)
            return true;

        if (stagedFiles[i].content != committed[index].content)
            return true;
    }

    return false;
}