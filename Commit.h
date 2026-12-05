
#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <vector>

using namespace std;

struct FileSnapshot {
    string path;
    vector<string> content;
};

using Snapshot = vector<FileSnapshot>;

class Commit {
private:
    int id;
    vector<int> parentIds;
    string message;
    string author;
    string email;
    string date;
    Snapshot snapshot;

public:
    Commit(int id,
           vector<int> parentIds,
           string message,
           string author,
           string email,
           string date,
           Snapshot snapshot);

    int getId() const;
    const vector<int>& getParentIds() const;
    string getMessage() const;
    string getAuthor() const;
    string getEmail() const;
    string getDate() const;
    const Snapshot& getSnapshot() const;
};

#endif
