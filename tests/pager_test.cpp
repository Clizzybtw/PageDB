#include "db_pager.hpp"
#include "db_constants.hpp"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <cstring>

int failures = 0;

void check(bool condition, const std::string &name){
    if(condition){
        std::cout << "PASS: " << name << "\n"; 
    } else {
        std::cout << "FAIL" << name << "\n";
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
    std::remove("test.db");
    Pager pager("test.db");
    char buf[PAGE_SIZE];

    std::fill(buf, buf + PAGE_SIZE, 'A');
    check(pager.writePage(0, buf), "write page 0");

    std::fill(buf, buf + PAGE_SIZE, 'C');
    check(pager.writePage(2, buf), "write page 2");

    check(pager.pageCount() == 3, "page count is 3");

    check(pager.readPage(0, buf), "read page 0");
    check(allBytesAre(buf, 'A'), "page 0 is all A");

    check(pager.readPage(1, buf), "read page 1");
    check(allBytesAre(buf, 0), "page 1 is all zeros");

    check(pager.readPage(2, buf), "read page 2");
    check(allBytesAre(buf, 'C'), "page 2 is all C");

    check(!pager.readPage(5, buf), "page 5 does not exist");
    check(allBytesAre(buf, 0), "missing page reads as zeros");

    std::remove("meta.db");
    {
        Pager mp("meta.db");
        MetaHeader m{};
        check (mp.readMeta(m), "new file has valid magic");
        check (m.rowCount == 0, "new file rowcount is 0");
        m.rowCount = 5;
        check(mp.writeMeta(m), "write row count 5");
    }
    {
        Pager mp("meta.db");
        MetaHeader m{};
        check(mp.readMeta(m), "reopened file has valid magic");
        check(m.rowCount == 5, "row count 5 survives reopen");
        std::fill(buf, buf + PAGE_SIZE, 'A');
        mp.writePage(0, buf);
        check(!mp.readMeta(m), "wrong magic is rejected");
    }
        std::remove("alloc.db");
    {
        Pager ap("alloc.db");
        check(ap.allocatePage() == 1, "first new page is 1");
        check(ap.allocatePage() == 2, "second new page is 2");
        check(ap.allocatePage() == 3, "third new page is 3");
        check(ap.freePage(2), "free page 2");
        check(ap.allocatePage() == 2, "freed page 2 is reused");
        check(ap.pageCount() == 4, "file did not grow");
        check(ap.freePage(1) && ap.freePage(3), "free pages 1 and 3");
        check(ap.allocatePage() == 3, "last freed comes back first");
        check(!ap.freePage(0), "page 0 cannot be freed");
    }
    {
        Pager ap("alloc.db");
        check(ap.allocatePage() == 1, "free list survives reopen");
        check(ap.allocatePage() == 4, "empty list grows the file");
    }
    std::cout << (failures == 0 ? "ALL PASSED" : "SOME FAILED") << "\n";
    return failures == 0 ? 0 : 1;
}