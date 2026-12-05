#include "File.h"

File::File(string fileName) {
    name = fileName;
}
string File::getName() const {
    return name;
}
vector<string> File::getLines() const {
    return lines;
}
void File::setLines(const vector<string>& newLines) { lines = newLines; }
void File::overwrite(const string& text) {
    lines.clear();
    lines.push_back(text);
}
void File::append(const string& text) {
    lines.push_back(text);
}
