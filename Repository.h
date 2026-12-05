#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <vector>

#include "Commit.h"
#include "staging.h"

class Repository
{
public:
    struct Branch
    {
        std::string name;
        int commitID;
    };
    bool checkout(const std::string& target, Snapshot& workspace);
private:
    bool initialized;
    bool detachedHEAD;
    int detachedCommitID;
     bool mergeInProgress;
    int mergeParentID;
    std::vector<std::string> conflictedFiles;

    std::string userName;
    std::string userEmail;

    int nextCommitID;

    std::vector<Commit> commits;
    std::vector<Branch> branches;

    std::string currentBranch;

    Staging staging;
    Snapshot committedFiles;

    int findBranch(const std::string& name) const;
    int findCommit(int id) const;

public:
    Repository();

    // Config
    void setUserName(const std::string& name);
    void setUserEmail(const std::string& email);
   
    std::string getUserName() const;
    std::string getUserEmail() const;

    // Init
    void init();
    bool isInitialized() const;

    // Add / Reset
    void add(const std::string& path,
             const Snapshot& workspace);

    void addAll(const Snapshot& workspace,
                const std::string& currentDirectory);

    void reset(const std::string& path);
    void resetAll();

    // Commit
    bool commit(const std::string& message,
                const std::string& date);
    void log() const;
    void status(const Snapshot& workspace) const;

// Diff
    void diff(const std::string& path,
          const Snapshot& workspace);
    // Branch
    void showBranches() const;
    void createBranch(const std::string& branchName);
    void deleteBranch(const std::string& branchName);
        // Merge
    bool merge(const std::string& branchName,
               Snapshot& workspace);

    // Info
    std::string getCurrentBranch() const;
    int getCurrentCommitID() const;

    Staging& getStaging();

    const Snapshot& getCommittedFiles() const;

    const std::vector<Commit>& getCommits() const;
};

#endif