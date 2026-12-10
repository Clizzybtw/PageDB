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
        meta.freeListHead = NO_PAGE;
        writeMeta(meta);
    }
}

// readMeta and writeMeta only valid for Page 0
bool Pager::readMeta(MetaHeader &meta){
    char buf[PAGE_SIZE];

    if(!readPage(0, buf)) return false; //check if page 0 readable completely

    std::memcpy(meta.magic, buf + META_MAGIC_OFFSET, sizeof(meta.magic)); 
    meta.rowCount = getU32(buf, META_ROW_COUNT_OFFSET);
    meta.freeListHead = getU32(buf, META_FREE_LIST_OFFSET);
    return std::memcmp(meta.magic, MAGIC, sizeof(MAGIC)) == 0; //std::memcmp(address1, address2, numberOfBytes) == 0 means both identical
}

bool Pager::writeMeta(const MetaHeader& meta) {
    char buf[PAGE_SIZE] = {};

    std::memcpy(buf + META_MAGIC_OFFSET, meta.magic, sizeof(meta.magic));
    putU32(buf, META_ROW_COUNT_OFFSET, meta.rowCount);
    putU32(buf, META_FREE_LIST_OFFSET, meta.freeListHead);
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

//allocatePage() removes a page from the free list.
uint32_t Pager::allocatePage(){
    //create empty metadata in RAM
    MetaHeader meta{};
    //Fill meta object from Page 0
    if(!readMeta(meta)) return NO_PAGE;
    //Temporary buffer with 0 initialization
    char buf[PAGE_SIZE] = {};
    //CASE 1 --> No free pages exist
    if(meta.freeListHead == NO_PAGE){
        //As there is already Page 0, the next page to be modified is the pageCount()
        uint32_t pageNum = pageCount();
        //writes 0 bytes at the end of the old file, creating new file
        if(!writePage(pageNum, buf)) return NO_PAGE;
        return pageNum;
    }
    //CASE 2 --> Free pages exist
    //Identify Free page
    uint32_t pageNum = meta.freeListHead;
    //read that page into buffer
    readPage(pageNum, buf);
    //update the head of the free list
    meta.freeListHead = getU32(buf, 0);
    if(!writeMeta(meta)) return NO_PAGE;
    std::fill(buf, buf + PAGE_SIZE, 0);
    if(!writePage(pageNum, buf)) return NO_PAGE;
    return pageNum;
}

//freePage() adds a page to the beginning of the free list
bool Pager::freePage(uint32_t pageNum) {
    //prevents freeing page 0 or page that doesn't exist
    if (pageNum == NO_PAGE || pageNum >= pageCount()) return false;
    MetaHeader meta{};
    if (!readMeta(meta)) return false;
    char buf[PAGE_SIZE] = {};
    //Store previous LL head in the new freed page
    putU32(buf, 0, meta.freeListHead);
    //writes 0 to the new freed page
    if (!writePage(pageNum, buf)) return false;
    meta.freeListHead = pageNum;
    return writeMeta(meta);
}