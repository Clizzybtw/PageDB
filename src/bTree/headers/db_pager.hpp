#pragma once
#include <cstdint> 
#include <fstream> 
#include <string>


class MetaHeader{
public:
    char magic[8];
    uint32_t rowCount;
};
class Pager {
public:
    explicit Pager(const std::string& path); 
    bool readPage(uint32_t pageNum, char* buf);
    bool writePage(uint32_t pageNum, const char* buf); //const --> write doesnt modify buffer ==> just memory to disk operation
    uint32_t pageCount(); //file size / 4096
    bool readMeta(MetaHeader& meta);
    bool writeMeta(const MetaHeader& meta);

private:
    std::fstream file; //avoid reopening of same file stream for each operation
};