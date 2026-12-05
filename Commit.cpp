#include "Commit.h"

Commit::Commit(int id,
               vector<int> parentIds,
               string message,
               string author,
               string email,
               string date,
               Snapshot snapshot) {

    this->id = id;
    this->parentIds = parentIds;
    this->message = message;
    this->author = author;
    this->email = email;
    this->date = date;
    this->snapshot = snapshot;
}

int Commit::getId() const {
    return id;
}

const vector<int>& Commit::getParentIds() const {
    return parentIds;
}

string Commit::getMessage() const {
    return message;
}

string Commit::getAuthor() const {
    return author;
}

string Commit::getEmail() const {
    return email;
}

string Commit::getDate() const {
    return date;
}

const Snapshot& Commit::getSnapshot() const {
    return snapshot;
}