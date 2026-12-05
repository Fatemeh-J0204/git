#ifndef STAGING_H
#define STAGING_H

#include <string>
#include <vector>
#include "Commit.h"

class Staging
{
private:
    Snapshot stagedFiles;

    int findFile(const std::string& path) const;

public:
    Staging();

    void addFile(const std::string& path,
                 const Snapshot& workspace);

    void addAll(const Snapshot& workspace,
                const Snapshot& committed,
                const std::string& currentDirectory);

    void resetFile(const std::string& path,
                   const Snapshot& committed);

    void resetAll(const Snapshot& committed);

    const Snapshot& getSnapshot() const;

    bool hasChanges(const Snapshot& committed) const;
};

#endif