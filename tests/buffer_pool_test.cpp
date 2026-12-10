#include "db_buffer_pool.hpp"
#include "db_constants.hpp"
#include "db_pager.hpp"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>

int failures = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "PASS: " << name << "\n";
    } else {
        std::cout << "FAIL: " << name << "\n";
        failures++;
    }
}

bool allBytesAre(const char* buf, char value) {
    for (uint32_t i = 0; i < PAGE_SIZE; i++) {
        if (buf[i] != value) return false;
    }
    return true;
}

int main() {
    std::remove("pool.db");
    Pager pager("pool.db");
    char buf[PAGE_SIZE];
    for (uint32_t id = 1; id <= 3; id++) {
        std::fill(buf, buf + PAGE_SIZE, static_cast<char>('A' + id - 1));
        pager.writePage(id, buf);
    }

    {
        BufferPool pool(pager, 2);
        check(pool.readPage(1, buf) && allBytesAre(buf, 'A'), "read page 1");
        check(pool.readPage(2, buf) && allBytesAre(buf, 'B'), "read page 2");
        check(pool.misses() == 2 && pool.hits() == 0, "first reads are misses");
        check(pool.readPage(1, buf) && pool.hits() == 1, "second read of page 1 is a hit");
        check(pool.readPage(3, buf) && allBytesAre(buf, 'C'), "read page 3, evicts page 2");
        check(pool.readPage(1, buf) && pool.hits() == 2, "page 1 still cached");
        check(pool.readPage(2, buf) && pool.misses() == 4, "page 2 was evicted");
        check(!pool.readPage(0, buf), "page 0 is refused");

        std::fill(buf, buf + PAGE_SIZE, 'Z');
        check(pool.writePage(2, buf), "write page 2 in pool");
        pager.readPage(2, buf);
        check(allBytesAre(buf, 'B'), "write stays in memory until flush");
        check(pool.flushAll(), "flush");
        pager.readPage(2, buf);
        check(allBytesAre(buf, 'Z'), "flush writes dirty page to disk");
    }

    {
        BufferPool pool(pager, 1);
        std::fill(buf, buf + PAGE_SIZE, 'Y');
        pool.writePage(3, buf);
        pool.readPage(1, buf);
        pager.readPage(3, buf);
        check(allBytesAre(buf, 'Y'), "evicting a dirty page saves it");
    }

    {
        BufferPool pool(pager, 4);
        std::fill(buf, buf + PAGE_SIZE, 'X');
        pool.writePage(1, buf);
    }
    pager.readPage(1, buf);
    check(allBytesAre(buf, 'X'), "destructor flushes dirty pages");

    std::cout << (failures == 0 ? "ALL PASSED" : "SOME FAILED") << "\n";
    return failures == 0 ? 0 : 1;
}