# C++ Database Engine — Development Log

## Project Overview

Building a small relational database engine from scratch in C++.

**Core objectives:**
- Page-based persistent storage
- Memory and buffer management
- Slotted pages and record management
- B+ tree indexing
- Dynamic schemas and multiple tables
- SQL tokenizer, parser and execution engine
- Testing, benchmarking and recovery

---

## Development Progress

### Day 1 — C++ REPL and Binary Storage

**Goal:** Build the initial command-line database interface.

**Implemented:**
- REPL using `std::getline()`
- Command parsing using `std::istringstream`
- `insert` and `select` commands
- Binary file storage
- `.exit` and `.count` commands

**Concepts learned:**
- `fstream`, `ifstream`, `ofstream`
- `istringstream`
- `reinterpret_cast`
- `sizeof()`
- `memcpy()`
- Pointers and references

---

### Day 2 — Pager and Page-Based Storage

**Goal:** Replace flat-file record storage with fixed-size pages.

**Design decisions:**
- Page size: 4096 bytes
- Page 0 reserved for metadata
- Data pages start from Page 1
- Pager manages disk-level page reads and writes

**Implemented:**
- `Pager` class
- `readPage()`
- `writePage()`
- `pageCount()`

**Concepts learned:**
- File offsets
- `seekg()` and `seekp()`
- `tellg()` and `gcount()`
- `std::streamoff`
- `static_cast`
- Page-based storage

**Testing:**
- Writing and reading pages
- Missing-page handling
- Page count verification
- Persistence after reopening

---

## Design Decisions

Record important architectural decisions here.

| Decision | Reason |
|---|---|
| 4096-byte pages | Fixed-size storage units |
| Page 0 for metadata | Separates metadata from records |
| Little-endian serialization | Explicit binary format |
| Pager abstraction | Separates disk I/O from database logic |

---

## Bugs and Issues

Document problems and their solutions.

### Issue: Incorrect page offset

**Problem:** Records were not being placed at the expected positions.

**Cause:** Incorrect page-number or row-offset calculation.

**Solution:** Separate page calculation from the byte offset within the page.

---

### Day 3 — Metadata Page and Rows in Pages

**Goal:** Store file-level facts in Page 0 and move row storage from a flat file into pages.

**Design decisions:**
- Page 0 holds a magic number (`"PRQE001"`) and the row count
- Each metadata field is written at a fixed byte offset in little-endian order, not by copying the whole struct
- Rows are 100 bytes, so 40 rows fit in a page; the leftover 96 bytes stay unused
- Row `n` goes in page `n / 40 + 1`, at byte `(n % 40) × 100`
- An insert writes the row's page first, then the row count, so a crash in between leaves the row uncounted rather than corrupt

**Implemented:**
- `MetaHeader` struct, `readMeta()`, `writeMeta()`
- `putU32()` / `getU32()` byte-order helpers (`db_bytes.hpp`)
- Constructor sets up Page 0 for a new file
- `appendRow()`, `printAll()`, `countRows()` rewritten to go through the Pager
- REPL refuses to open a file without the magic number

**Concepts learned:**
- Magic numbers vs checksums
- Struct padding and endianness, and why raw struct copies aren't portable
- Bit masking (`& 0xFF`) and shifting (`>>`, `<<`)
- `std::memcpy`, `std::memcmp`
- `inline` functions in headers
- Scope, destructors and `{}` zero-initialisation
- Unit tests, exit codes, shell pipes

**Testing:**
- New file has a valid magic number and row count 0
- Row count survives closing and reopening the file
- Wrong magic number is rejected
- 41 inserts span two data pages; `select` and `.count` return all 41

### Day 4 — page allocation and free list
**Goal:** To support reuse of pages after deletion, without reuse the file only ever grows. With reuse, a new page takes a free one first.

**Design decisions:** 
- 
## Current Limitations

- Fixed-size Row structure
- Single-table implementation
- No free-list management yet
- No buffer pool yet
- No B+ tree indexing yet
- No transaction support yet

---

## Next Milestones

- [ ] Integrate Pager with insert/select
- [ ] Implement page allocation and free list
- [ ] Implement buffer pool with LRU
- [ ] Implement slotted pages
- [ ] Implement B+ tree

---
