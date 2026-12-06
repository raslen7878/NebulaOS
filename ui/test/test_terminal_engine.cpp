#include <iostream>
#include <vector>
#include <string>

#include "nebula/sys/filesystem.hpp"

int main()
{
    using namespace nebula::sys::filesystem;
    using nebula::sys::Status;

    std::string homedir = std::string(getenv("HOME")) + "/NebulaOS-Test";

    // Ensure test dir exists
    Status s = createDirectory(homedir);
    if (!s) {
        std::cout << "createDirectory: " << s.message << "\n";
    } else {
        std::cout << "Created test dir: " << homedir << "\n";
    }

    // cd into it
    s = changeDirectory(homedir);
    if (!s) { std::cout << "cd: " << s.message << "\n"; return 1; }
    std::string cwd;
    s = currentDirectory(cwd);
    std::cout << "cwd: " << (s ? cwd : std::string("<err>")) << "\n";

    // touch hello.txt
    std::string file = homedir + "/hello.txt";
    s = writeFile(file, "Hello Nebula\n");
    if (!s) { std::cout << "touch: " << s.message << "\n"; }
    else { std::cout << "Created file: " << file << "\n"; }

    // ls
    std::vector<std::string> entries;
    s = listDirectory(homedir, entries);
    if (!s) { std::cout << "ls: " << s.message << "\n"; }
    else {
        std::cout << "ls entries:\n";
        for (auto &e : entries) std::cout << "  " << e << "\n";
    }

    // cat
    std::string content;
    s = readFile(file, content);
    if (!s) { std::cout << "readFile: " << s.message << "\n"; }
    else { std::cout << "cat output:\n" << content << "\n"; }

    // cd ..
    s = changeDirectory("/");
    s = currentDirectory(cwd);
    std::cout << "after cd /, cwd: " << (s ? cwd : std::string("<err>")) << "\n";

    return 0;
}
