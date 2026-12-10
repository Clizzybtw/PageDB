#pragma once
#include "db_constants.hpp"
#include "db_pager.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <list>
#include <unordered_map>

struct Frame{
    std::array<char, PAGE_SIZE> data{}; // std::array object
    bool dirty = false;
    std::list<uint32_t>::iterator lruPos;
};

class BufferPool {
public:
    BufferPool(Pager& pager, size_t capacity);
    ~BufferPool();
    bool readPage(uint32_t pageNum, char* buf);
    bool writePage(uint32_t pageNum, const char* buf);
    bool flushAll();
    void discard(uint32_t pageNum);
    size_t hits() const;
    size_t misses() const;

private:
    Frame* fetch(uint32_t pageNum);
    void touch(Frame& frame, uint32_t pageNum);
    bool evictOne();

    Pager& pager;
    size_t capacity;
    std::unordered_map<uint32_t, Frame> frames;
    std::list<uint32_t> lru;
    size_t hitCount = 0;
    size_t missCount = 0;
};