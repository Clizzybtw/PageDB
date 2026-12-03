#include <iostream>
#include <fstream>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <sstream>
#include <string>

struct Row{
    uint32_t id;
    char name[32];
    char email[64];
};

static_assert(std::is_trivially_copyable_v<Row>);

Row makeRow(uint32_t id, const char* name, const char* email){
    Row r{};
    r.id = id;
    strncpy(r.name, name, sizeof(r.name)-1);
    strncpy(r.email, email, sizeof(r.email)-1);
    return r;
}

void appendRow(const Row& r){
    const char* bytes = reinterpret_cast<const char*>(&r);
    std::ofstream out("users.db", std::ios::binary | std::ios::app);
    out.write(bytes, sizeof(r));
}

void printAll(){
    std::ifstream in("users.db", std::ios::binary);
    Row r{};
    while(in.read(reinterpret_cast<char*>(&r), sizeof(Row))){
        std::cout << r.id << "|" << r.name << "|" << r.email << "\n";
    }
}

Row readRow(int n){
    std::ifstream in("users.db", std::ios::binary);
    Row r{};
    in.seekg(n*sizeof(Row));
    if(!in.read(reinterpret_cast<char*>(&r), sizeof(Row))){
        std::cout << "Row not found\n";
    }
    return r;
}
void updateEmail(int n, const char* newEmail){
    Row r{};
    std::fstream f("users.db", std::ios::in | std::ios::out | std::ios::binary);
    f.seekg(n*sizeof(Row));
     if(!f.read(reinterpret_cast<char*>(&r), sizeof(Row))){
        std::cout << "Row not found\n";
        return;
    }
    std::memset(r.email, 0, sizeof(r.email));
    strncpy(r.email, newEmail, sizeof(r.email)-1);
    f.seekp(n*sizeof(Row));
    f.write(reinterpret_cast<const char*>(&r), sizeof(Row));
}

int countRows(){
    std::ifstream in("users.db", std::ios::binary);
    if(!in.is_open()) return 0;
    in.seekg(0, std::ios::end);
    long long size = in.tellg();
    return size / sizeof(Row);
}
    

int main() {
    std::string line;
    while (true) {
        std::cout << "db > ";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        if (line == ".exit") break;
        if (line == ".count") {
            std::cout << countRows() << " rows\n";
            continue;
        }
        std::istringstream ss(line);
        std::string cmd;
        ss >> cmd;
        if (cmd == "insert") {
            uint32_t id;
            std::string name, email;
            if (!(ss >> id >> name >> email)) {
                std::cout << "Syntax error\n";
                continue;
            }
            appendRow(makeRow(id, name.c_str(), email.c_str()));
            std::cout << "Inserted.\n";
        } else if (cmd == "select") {
            printAll();
        } else {
            std::cout << "Unrecognized command: " << line << "\n";
        }
    }
}