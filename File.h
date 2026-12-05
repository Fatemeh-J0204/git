#ifndef FILE_H
#define FILE_H

#include <string>
#include <vector>

using namespace std;

class File {
private:
    string name;
    vector<string> lines;

public:
    File(string fileName);

    string getName() const;
    vector<string> getLines() const;
    void setLines(const vector<string>& newLines);

    void overwrite(const string& text);
    void append(const string& text);
};

#endif
