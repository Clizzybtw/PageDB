#include "db_pager.hpp"
#include "db_constants.hpp"
#include <algorithm> //std::fill() to initialize buffer

Pager::Pager(const std::string& path) { //:: ==> scope resolution operator
    file.open(path, std::ios::in | std::ios::out | std::ios::binary); 
    if (!file.is_open()) {
        std::ofstream create(path, std::ios::binary); 
        create.close();
        file.open(path, std::ios::in | std::ios::out | std::ios::binary);
    }
}

bool Pager::readPage(uint32_t pageNum, char* buf) { //Buffer[PAGE_SIZE] in RAM(Memory) from Pager reads 
    std::fill(buf, buf + PAGE_SIZE, 0);
    file.clear(); //clear eofbit or failbit flags
    file.seekg(static_cast<std::streamoff>(pageNum) * PAGE_SIZE); //as both are uint32_t, we static cast it to maintain 32 bit after multiplication
    file.read(buf, PAGE_SIZE); 
    bool full = file.gcount() == PAGE_SIZE; //gcount() --> number of characters read by the last unformatted input operation (if 4096==4096 read then true)
    file.clear();
    return full; //even if false, partial reads can occur
}

bool Pager::writePage(uint32_t pageNum, const char* buf) {
    file.clear();
    file.seekp(static_cast<std::streamoff>(pageNum) * PAGE_SIZE);
    file.write(buf, PAGE_SIZE);
    file.flush();
    return static_cast<bool>(file);
}

uint32_t Pager::pageCount() {
    file.clear();
    file.seekg(0, std::ios::end);
    return static_cast<uint32_t>(file.tellg() / PAGE_SIZE);
}