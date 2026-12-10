#include "db_buffer_pool.hpp"
#include <cstring>

BufferPool::BufferPool(Pager& pager, size_t capacity) : pager(pager), capacity(capacity) {}

BufferPool::~BufferPool() {
    flushAll();
}

size_t BufferPool::hits() const {
    return hitCount;
}

size_t BufferPool::misses() const {
    return missCount;
}

void BufferPool::touch(Frame& frame, uint32_t pageNum){
    lru.erase(frame.lruPos);
    lru.push_front(pageNum);
    frame.lruPos = lru.begin();
}

bool BufferPool::evictOne(){
    if(lru.empty()) return false;
    uint32_t victim = lru.back(); //returns the last page ID in the linked list.
    auto it = frames.find(victim);
    Frame& frame = it->second;
    if(frame.dirty){
        if(!pager.writePage(victim, frame.data.data())) //.data() is a member function of std::array which is char* pointing to first byte
            return false;
    }
    lru.pop_back();
    frames.erase(it);
    return true;
}

Frame* BufferPool::fetch(uint32_t pageNum){
    auto it = frames.find(pageNum);

    //Case 1: cache hit
    if(it != frames.end()){
        hitCount++;
        touch(it->second, pageNum);
        return &it->second;
    }

    //Case 2: cache miss
    missCount++;

    //Evict a page if pool is full
    if(frames.size() >= capacity){
        if(!evictOne()) return nullptr;
    }

    //Create a new frame
    Frame& frame = frames[pageNum];

    //Load the page from disk
    if(!pager.readPage(pageNum, frame.data.data())){
        frames.erase(pageNum);
        return nullptr;
    }

    //Update LRU
    lru.push_front(pageNum);
    frame.lruPos = lru.begin();
    return &frame;
}
//Copy 4096 bytes from the frame into the caller's buffer.
bool BufferPool::readPage(uint32_t pageNum, char* buf){
    if(pageNum == NO_PAGE) return false;
    Frame* frame = fetch(pageNum);
    if(frame == nullptr) return false;
    std::memcpy(buf, frame->data.data(), PAGE_SIZE);
    return true;
}
//for implementing write-back(write to disk once when flushed or evicted)
bool BufferPool::writePage(uint32_t pageNum, const char* buf) {
    if (pageNum == NO_PAGE) return false;
    Frame* frame = fetch(pageNum);
    if (frame == nullptr) return false;
    std::memcpy(frame->data.data(), buf, PAGE_SIZE);
    frame->dirty = true;
    return true; 
}

bool BufferPool::flushAll(){
    //iterate the unordered map : O(n)
    for(auto& entry : frames){
        uint32_t pageNum = entry.first;
        Frame& frame = entry.second;
        if(frame.dirty){
            if(!pager.writePage(pageNum, frame.data.data())) return false;
            frame.dirty = false;
        }
    }
    return true;
}

void BufferPool::discard(uint32_t pageNum){
    auto it = frames.find(pageNum);
    if(it == frames.end()) return;
    lru.erase(it->second.lruPos);
    frames.erase(it);
}