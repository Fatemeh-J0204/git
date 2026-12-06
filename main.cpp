#include "FileSystem.h"
#include "Repository.h"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

static string joinPath(const vector<string>& parts) {
    string out;
    for (const string& p : parts) out += (out.empty() ? "" : "/") + p;
    return out;
}

int main() {
    FileSystem fs;
    Repository repo;
    vector<string> repoRoot;
    bool initialized = false;
    string line;
    while (cout << "$ " && getline(cin, line)) {
        stringstream in(line); string cmd; in >> cmd;
        if (cmd.empty()) continue;
        try {
            if (cmd == "exit") { string x; if (in >> x) throw runtime_error("extra arguments"); break; }
            if (cmd == "pwd") { string x; if (in >> x) throw runtime_error("extra arguments"); cout << fs.pwd() << '\n'; }
            else if (cmd == "ls") { string x; if (in >> x) throw runtime_error("extra arguments"); fs.ls(); }
            else if (cmd == "mkdir" || cmd == "cd" || cmd == "touch" || cmd == "cat" || cmd == "rm") {
                string arg, extra; if (!(in >> arg) || (in >> extra)) throw runtime_error("invalid arguments");
                bool ok = cmd == "mkdir" ? fs.mkdir(arg) : cmd == "cd" ? fs.cd(arg) : cmd == "touch" ? fs.touch(arg) : cmd == "cat" ? fs.cat(arg) : fs.rm(arg);
                if (!ok) throw runtime_error("operation failed");
            } else if (cmd == "echo") {
                string rest; getline(in, rest); size_t start = rest.find_first_not_of(" \t");
                if (start == string::npos || rest[start] != '"') throw runtime_error("invalid echo");
                size_t end = rest.find('"', start + 1); if (end == string::npos) throw runtime_error("invalid echo");
                string text = rest.substr(start + 1, end - start - 1); stringstream args(rest.substr(end + 1)); string op, name, extra;
                if (!(args >> op >> name) || (args >> extra) || (op != ">" && op != ">>")) throw runtime_error("invalid echo");
                if (!fs.echo(text, name, op == ">>")) throw runtime_error("write failed");
            } else if (cmd == "git") {
                string sub; if (!(in >> sub)) throw runtime_error("missing git command");
                if (sub == "config") {
                    string key; if (!(in >> key)) throw runtime_error("missing config key");
                    in >> ws; if (in.get() != '"') throw runtime_error("expected quoted value"); string value; getline(in, value, '"'); string extra; if (in >> extra) throw runtime_error("extra arguments");
                    if (key == "user.name") repo.setUserName(value); else if (key == "user.email") repo.setUserEmail(value); else throw runtime_error("unknown config key");
                } else if (sub == "init") {
                    string extra; if (in >> extra || initialized) throw runtime_error("repository already initialized or invalid arguments");
                    repoRoot = fs.currentPathParts(); initialized = true; repo.init();
                } else {
                    if (!initialized) throw runtime_error("repository not initialized");
                    vector<string> cwd = fs.currentPathParts();
                    if (cwd.size() < repoRoot.size() || !equal(repoRoot.begin(), repoRoot.end(), cwd.begin()))
                        throw runtime_error("current directory is outside repository");
                    Snapshot absSnapshot = fs.snapshot(); Snapshot ws;
                    string prefix = joinPath(repoRoot); if (!prefix.empty()) prefix += "/";
                    for (const auto& e : absSnapshot) {
                        if (!prefix.empty() && e.path.compare(0, prefix.size(), prefix) != 0) continue;
                        string rel = prefix.empty() ? e.path : e.path.substr(prefix.size());
                        ws.push_back(FileSnapshot{rel, e.content});
                    }
                    if (sub == "add") {
                        string name, extra; if (!(in >> name) || (in >> extra)) throw runtime_error("invalid arguments");
                        if (name == ".") { repo.addAll(ws, joinPath(vector<string>(cwd.begin() + repoRoot.size(), cwd.end()))); }
                        else {
                            vector<string> parts = fs.pathParts(name); string absolute = joinPath(parts);
                            if (parts.size() < repoRoot.size() || !equal(repoRoot.begin(), repoRoot.end(), parts.begin())) throw runtime_error("path outside repository");
                            string relative = absolute.substr(prefix.empty() ? 0 : prefix.size());
                            bool exists = false; for (const auto& f : ws) if (f.path == relative) exists = true;
                            bool tracked = false; for (const auto& f : repo.getCommittedFiles()) if (f.path == relative) tracked = true;
                            if (!exists && !tracked) throw runtime_error("file not found");
                            repo.add(relative, ws);
                        }
                    } else if (sub == "reset") { string n, x; if (!(in >> n) || (in >> x)) throw runtime_error("invalid arguments"); vector<string> parts = fs.pathParts(n); if (parts.size() < repoRoot.size() || !equal(repoRoot.begin(), repoRoot.end(), parts.begin())) throw runtime_error("path outside repository"); repo.reset(joinPath(vector<string>(parts.begin() + repoRoot.size(), parts.end()))); }
                    else if (sub == "status") { string x; if (in >> x) throw runtime_error("extra arguments"); repo.status(ws); }
                    else if (sub == "log") { string x; if (in >> x) throw runtime_error("extra arguments"); repo.log(); }
                    else if (sub == "commit") {
                        string flag, msg, x;
                        if (!(in >> flag) || flag != "-m") throw runtime_error("expected -m");
                        in >> std::ws;
                        if (in.get() != '"') throw runtime_error("expected quoted message");
                        getline(in, msg, '"');
                        if (!in || (in >> x)) throw runtime_error("invalid or extra commit message text");
                        repo.commit(msg, "");
                    }
                    else if (sub == "branch") { string arg, x; if (!(in >> arg)) repo.showBranches(); else if (arg == "-d") { string name; if (!(in >> name) || (in >> x)) throw runtime_error("invalid arguments"); repo.deleteBranch(name); } else { if (in >> x) throw runtime_error("extra arguments"); repo.createBranch(arg); } }
                    else if (sub == "checkout") { string target, x; if (!(in >> target) || (in >> x)) throw runtime_error("invalid arguments"); Snapshot before = repo.getCommittedFiles(); if (repo.checkout(target, ws)) { vector<string> tracked; for (const auto& f : before) tracked.push_back(f.path); if (!fs.applySnapshot(ws, tracked, repoRoot)) throw runtime_error("could not update workspace"); } }
                    else if (sub == "diff") { string p, x; if (!(in >> p) || (in >> x)) throw runtime_error("invalid arguments"); vector<string> parts = fs.pathParts(p); if (parts.size() < repoRoot.size() || !equal(repoRoot.begin(), repoRoot.end(), parts.begin())) throw runtime_error("path outside repository"); repo.diff(joinPath(vector<string>(parts.begin() + repoRoot.size(), parts.end())), ws); }
                    else if (sub == "merge") { string b, x; if (!(in >> b) || (in >> x)) throw runtime_error("invalid arguments"); Snapshot before = repo.getCommittedFiles(); if (repo.merge(b, ws)) { vector<string> tracked; for (const auto& f : before) tracked.push_back(f.path); if (!fs.applySnapshot(ws, tracked, repoRoot)) throw runtime_error("could not update workspace"); } }
                    else throw runtime_error("unknown git command");
                }
            } else throw runtime_error("unknown command");
        } catch (const exception& e) { cout << "Error: " << e.what() << ".\n"; }
          catch (...) { cout << "Error: Invalid command or arguments.\n"; }
    }
    return 0;
}
