#include "db_pager.hpp"
#include "db_constants.hpp"
#include <algorithm> //std::fill() to initialize buffer
#include <cstring> //std::memcpy() to directly operate on memory(byte by byte)
#include "db_bytes.hpp"


Pager::Pager(const std::string& path) { //:: ==> scope resolution operator
    file.open(path, std::ios::in | std::ios::out | std::ios::binary); 
    if (!file.is_open()) {
        std::ofstream create(path, std::ios::binary); 
        create.close();
        file.open(path, std::ios::in | std::ios::out | std::ios::binary);
    }
    //for a newly created db which is empty
    if(pageCount() == 0){
        MetaHeader meta{};

        std::memcpy(meta.magic, MAGIC, sizeof(MAGIC)); 
        meta.rowCount = 0;

        writeMeta(meta);
    }
}

// readMeta and writeMeta only valid for Page 0
bool Pager::readMeta(MetaHeader &meta){
    char buf[PAGE_SIZE];

    if(!readPage(0, buf)) return false;

    std::memcpy(meta.magic, buf + META_MAGIC_OFFSET, sizeof(meta.magic)); 
    meta.rowCount = getU32(buf, META_ROW_COUNT_OFFSET);
    return std::memcmp(meta.magic, MAGIC, sizeof(MAGIC)) == 0; //std::memcmp(address1, address2, numberOfBytes) == 0 means both identical
}

bool Pager::writeMeta(const MetaHeader& meta) {
    char buf[PAGE_SIZE] = {};

    std::memcpy(buf + META_MAGIC_OFFSET, meta.magic, sizeof(meta.magic));
    putU32(buf, META_ROW_COUNT_OFFSET, meta.rowCount);
    return writePage(0, buf);
}

bool Pager::readPage(uint32_t pageNum, char* buf) { //Buffer[PAGE_SIZE] in RAM(Memory) from Pager reads 
    std::fill(buf, buf + PAGE_SIZE, 0);
    file.clear(); //clear eofbit or failbit flags
    file.seekg(static_cast<std::streamoff>(pageNum) * PAGE_SIZE); //as both are uint32_t, we static cast it to maintain 64 bit after multiplication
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