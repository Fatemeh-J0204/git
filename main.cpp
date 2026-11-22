#include <iostream>
#include <string>
#include <sstream>
#include "FileSystem.h"

using namespace std;

int main() {
    FileSystem fs;
    string commandLine;

    while (true) {
        cout << "$ ";

        if (!getline(cin, commandLine)) {
            break;
        }

        stringstream input(commandLine);
        string command;
        input >> command;

        if (command.empty()) {
            continue;
        }

        try {
            if (command == "exit") {
                string extra;

                if (input >> extra) {
                    throw 1;
                }

                break;
            }

            else if (command == "pwd") {
                string extra;

                if (input >> extra) {
                    throw 1;
                }

                cout << fs.pwd() << endl;
            }

            else if (command == "ls") {
                string extra;

                if (input >> extra) {
                    throw 1;
                }

                fs.ls();
            }

            else if (command == "mkdir") {
                string name, extra;

                if (!(input >> name) || (input >> extra)) {
                    throw 1;
                }

                if (!fs.mkdir(name)) {
                    throw 1;
                }
            }

            else if (command == "cd") {
                string path, extra;

                if (!(input >> path) || (input >> extra)) {
                    throw 1;
                }

                if (!fs.cd(path)) {
                    throw 1;
                }
            }

            else if (command == "touch") {
                string name, extra;

                if (!(input >> name) || (input >> extra)) {
                    throw 1;
                }

                if (!fs.touch(name)) {
                    throw 1;
                }
            }

            else if (command == "cat") {
                string name, extra;

                if (!(input >> name) || (input >> extra)) {
                    throw 1;
                }

                if (!fs.cat(name)) {
                    throw 1;
                }
            }

            else if (command == "rm") {
                string name, extra;

                if (!(input >> name) || (input >> extra)) {
                    throw 1;
                }

                if (!fs.rm(name)) {
                    throw 1;
                }
            }

            else if (command == "echo") {
                string rest;
                getline(input, rest);

                size_t start = rest.find_first_not_of(" \t");

                if (start == string::npos || rest[start] != '"') {
                    throw 1;
                }

                size_t end = rest.find('"', start + 1);

                if (end == string::npos) {
                    throw 1;
                }

                string text = rest.substr(start + 1, end - start - 1);

                stringstream arguments(rest.substr(end + 1));
                string operation, fileName, extra;

                if (!(arguments >> operation >> fileName) ||
                    (arguments >> extra)) {
                    throw 1;
                }

                if (operation != ">" && operation != ">>") {
                    throw 1;
                }

                if (!fs.echo(text, fileName, operation == ">>")) {
                    throw 1;
                }
            }

            else {
                throw 1;
            }
        }

        catch (...) {
            cout << "Error: Invalid command or arguments." << endl;
        }
    }

    return 0;
}