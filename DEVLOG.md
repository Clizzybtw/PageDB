# PRQE — C++ Database Engine Development Log

## Project Overview

Building a lightweight relational database engine from scratch in C++.

**Core objectives:**
- Page-based persistent storage
- Memory management and LRU caching
- Slotted pages and record management
- B+ tree indexing
- Dynamic schemas and multiple tables
- SQL parsing and query execution
- Testing, benchmarking and crash recovery

---

## Development Progress

### Day 1 — REPL and Binary Storage

**Goal:** Build a command-line interface with persistent record storage.

**Implemented:**
- REPL using `std::getline()` and `std::istringstream`
- `insert`, `select`, `.count` and `.exit` commands
- Fixed-size binary record storage

**Concepts learned:**
- File streams: `fstream`, `ifstream`, `ofstream`
- Pointers, references and `sizeof()`
- `reinterpret_cast` and `std::memcpy`
- Basic command parsing

---

### Day 2 — Pager and Page-Based Storage

**Goal:** Replace flat-file storage with fixed-size pages.

**Design decisions:**
- Fixed page size of 4096 bytes
- Page 0 reserved for metadata; data starts from Page 1
- Pager abstraction separates disk I/O from record operations
- Page location calculated as `pageNum * PAGE_SIZE`

**Implemented:**
- `Pager` class
- `readPage()`, `writePage()` and `pageCount()`

**Concepts learned:**
- File offsets and `std::streamoff`
- `seekg()`, `seekp()`, `tellg()` and `gcount()`
- Stream state management and `static_cast`

**Testing:**
- Page reads and writes
- Missing-page handling
- Page count verification
- Persistence after reopening

---

### Day 3 — Metadata and Record Storage

**Goal:** Persist file metadata and organize records within pages.

**Design decisions:**
- Page 0 stores magic number (`PRQE001`) and total row count
- Explicit little-endian serialization using fixed byte offsets
- Each row occupies 100 bytes; 40 rows per page, with 96 unused bytes
- Row location:
  - Page: `n / ROWS_PER_PAGE + 1`
  - Offset: `(n % ROWS_PER_PAGE) * sizeof(Row)`
- Write the data page before updating metadata to reduce
  inconsistency during interrupted inserts

**Implemented:**
- `MetaHeader`, `readMeta()` and `writeMeta()`
- `putU32()` and `getU32()` in `db_bytes.hpp`
- Automatic metadata initialization for new files
- Pager-based `appendRow()`, `printAll()` and `countRows()`
- Database validation using the magic number

**Concepts learned:**
- Serialization, endianness and struct padding
- Bit masking, shifting and bitwise OR
- `std::memcpy` and `std::memcmp`
- Magic numbers vs checksums
- Inline functions, object lifetime and zero initialization
- Unit testing and process exit codes

**Testing:**
- Metadata initialization and persistence
- Invalid magic number rejection
- 41 records spanning two data pages

---

### Day 4 — Page Allocation and Free List

**Goal:** Reuse unused pages instead of continuously growing the file.

**Design decisions:**
- Persistent singly linked free list stored within free pages
- Free-list head stored at bytes 12–15 of Page 0
- First 4 bytes of each free page store the next free page ID
- `NO_PAGE = 0` acts as the sentinel
- LIFO ordering for page reclamation and reuse

**Implemented:**
- `allocatePage()` — Reuses a free page or extends the file
- `freePage()` — Adds an unused page to the free-list head
- Extended metadata serialization to persist `freeListHead`

**Concepts learned:**
- Page allocation and reclamation
- Persistent linked lists
- Sentinel values and LIFO operations
- Disk space management

**Complexity:**
- Allocation: O(1)
- Reclamation: O(1)
- Fixed page size assumed; disk I/O latency excluded

---

## Architectural Decisions

| Decision | Reason |
|---|---|
| 4096-byte pages | Consistent storage and I/O units |
| Page 0 for metadata | Separates file metadata from records |
| Little-endian serialization | Explicit, portable metadata format |
| Pager abstraction | Separates disk I/O from storage logic |
| Persistent free list | Reuses pages without additional storage structures |
| LIFO page reuse | Constant-time allocation and reclamation |

---

## Bugs and Issues

### Incorrect Page Offset

- **Problem:** Records were placed at incorrect positions.
- **Cause:** Incorrect page or row-offset calculation.
- **Solution:** Separate page identification from intra-page byte offsets.

---

## Current Limitations

- Fixed-size records and single-table support
- No record-level deletion or space reuse
- No double-free detection
- No buffer pool or B+ tree indexing
- No transaction support or crash recovery

---