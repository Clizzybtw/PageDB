#include <iostream>
#include <fstream>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <sstream>
#include <string>
#include "db_pager.hpp"
#include "db_constants.hpp"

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

//number of rows in the page
constexpr uint32_t ROWS_PER_PAGE = static_cast<uint32_t>(PAGE_SIZE / sizeof(Row));

//Which page should contain row index n
uint32_t rowPage(uint32_t n){
    return n / ROWS_PER_PAGE + 1;
}
//Location of the Row in the page
uint32_t rowOffset(uint32_t n){
    return (n % ROWS_PER_PAGE) * sizeof(Row); //if n = 16, Rowsperpage = 14 ==> 16%14 = 2 and sizeof(Row) = 292 then rowOffset = 2 * 292 
}
/*
1.Checks if Page 0 meta data matches
2.Creates a Buffer and gets row number from metadata rowCount
3.
*/
bool appendRow(Pager& pager, const Row& r){
    MetaHeader meta{};
    //.readMeta(MetaHeader &meta) recieves the above uninitialized object as reference
    if(!pager.readMeta(meta)) return false; //readMeta returns 0 for comparison with magicnumber
    uint32_t n = meta.rowCount;
    char buf[PAGE_SIZE];
    pager.readPage(rowPage(n), buf);
    std::memcpy(buf + rowOffset(n), &r, sizeof(Row)); //void* memcpy(void* destination, const void* source, size_t size);
    if(!pager.writePage(rowPage(n), buf)) return false;
    meta.rowCount = n + 1;
    if (!pager.writeMeta(meta)) return false;
    return true;
}

void printAll(Pager& pager){
    MetaHeader meta{};
    if(!pager.readMeta(meta)) return;
    char buf[PAGE_SIZE];
    for(uint32_t i = 0; i < meta.rowCount; i++){
        if((i % ROWS_PER_PAGE) == 0) pager.readPage(rowPage(i), buf);
        Row r{};
        std::memcpy(&r, buf + rowOffset(i), sizeof(Row));
        std::cout << r.id << "|" << r.name << "|" << r.email << "\n";
    }
}

uint32_t countRows(Pager& pager){
    MetaHeader meta{};
    if(!pager.readMeta(meta)) return false;
    return meta.rowCount;
}
    
int main() {
    Pager pager("prqe.db");
    MetaHeader meta{};
    if (!pager.readMeta(meta)) {
        std::cout << "prqe.db is not a PRQE database\n";
        return 1;
    }
    std::string line;
    while (true) {
        std::cout << "db > ";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;
        if (line == ".exit") break;
        if (line == ".count") {
            std::cout << countRows(pager) << " rows\n";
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
            if (!appendRow(pager, makeRow(id, name.c_str(), email.c_str()))) {
                std::cout << "Insert failed\n";
            } else {
                std::cout << "Inserted.\n";
            }
        } else if (cmd == "select") {
            printAll(pager);
        } else {
            std::cout << "Unrecognized command: " << line << "\n";
        }
    }
}