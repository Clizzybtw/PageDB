# C++ Revision Notes — Memory Manipulation & File I/O

## 1. Memory Manipulation Functions (`<cstring>`)

### A. memcpy()

**Purpose:** Copies raw bytes from one memory location to another.

```cpp
memcpy(destination, source, numberOfBytes);
```

Example:

```cpp
Row r;
char buf[4096];

memcpy(buf, &r, sizeof(Row));
```

- `buf`: Destination address.
- `&r`: Source address (address of Row object).
- `sizeof(Row)`: Number of bytes to copy.

**Remember:**
- Normal object: use `&object`.
- Pointer: pass the pointer itself.
- Array: pass the array name (decays to pointer to first element).
- Source and destination must not overlap.

Database use:
```cpp
memcpy(buf + rowOffset(n), &r, sizeof(Row));
```
Copies a Row into the correct position inside a page buffer.

### B. memset()

**Purpose:** Sets a specified number of bytes to the same byte value.

```cpp
memset(destination, value, numberOfBytes);
```

Example:

```cpp
char buf[4096];
memset(buf, 0, sizeof(buf));
```

Sets all bytes to zero.

Database use: Initializing a page buffer before writing metadata.

Note: `memset` works byte by byte, not according to the logical value of an object.

### C. memcmp()

**Purpose:** Compares two memory regions (checks whats in the address --> the value) byte by byte.

```cpp
memcmp(address1, address2, numberOfBytes);
//CONCEPTUALLY
for (int i = 0; i < numberOfBytes; i++) {
    if (address1[i] != address2[i]) {
        // Bytes differ
    }
}
```

Returns:
- `0`: Both regions are identical.
- Negative: First differing byte in the first region is smaller.
- Positive: First differing byte in the first region is greater.

Database use:

```cpp
memcmp(meta.magic, MAGIC, sizeof(MAGIC)) == 0
```

Checks whether the stored magic number matches the expected magic number.

### D. memmove()

**Purpose:** Copies bytes safely even when source and destination overlap.

```cpp
memmove(destination, source, numberOfBytes);
```

Example:

```cpp
char buf[] = "ABCDE";
memmove(buf + 1, buf, 4);
```

Result: `AABCD`

Difference:
- `memcpy()`: Source and destination must not overlap.
- `memmove()`: Overlapping regions are allowed.

---

## 2. Algorithm Functions (`<algorithm>`)

### A. std::fill()

**Purpose:** Fills an element range with a specified value.

```cpp
std::fill(start, end, value);
```

Example:

```cpp
char buf[4096];
std::fill(buf, buf + 4096, 0);
```

- `buf`: Starting position.
- `buf + 4096`: Ending position (exclusive).
- `0`: Value used to fill the range.

Important: The end iterator is excluded.

Database use:

```cpp
std::fill(buf, buf + PAGE_SIZE, 0);
```

Initializes the entire page buffer.

### B. std::copy()

**Purpose:** Copies elements from one range into another.

```cpp
std::copy(sourceStart, sourceEnd, destinationStart);
```

Example:

```cpp
int a[] = {1, 2, 3};
int b[3];

std::copy(a, a + 3, b);
```

Result: `b = {1, 2, 3}`

Difference:
- `memcpy()` copies raw bytes.
- `std::copy()` copies elements using their assignment operations.

---

## 3. File Handling Functions (`<fstream>`)

### A. file.read()

**Purpose:** Reads bytes from a file into a memory buffer.

```cpp
file.read(buffer, numberOfBytes);
```

Example:

```cpp
char buf[4096];
file.read(buf, PAGE_SIZE);
```

- `buf`: Destination buffer.
- `PAGE_SIZE`: Number of bytes to read.

Takes a writable `char*` because it modifies the buffer.

### B. file.write()

**Purpose:** Writes bytes from memory into a file.

```cpp
file.write(buffer, numberOfBytes);
```

Example:

```cpp
file.write(buf, PAGE_SIZE);
```

Takes a `const char*` because it reads from the buffer without modifying it.

### C. file.seekg()

**Purpose:** Moves the file's read position.

```cpp
file.seekg(position);
```

Database example:

```cpp
file.seekg(static_cast<std::streamoff>(pageNum) * PAGE_SIZE);
```

`g` means get/read.

### D. file.seekp()

**Purpose:** Moves the file's write position.

```cpp
file.seekp(position);
```

`p` means put/write.

### E. file.tellg()

**Purpose:** Returns the current read position.

Example:

```cpp
file.seekg(0, std::ios::end);
long long size = file.tellg();
```

Moving to the end and calling `tellg()` gives the file size, provided the operation succeeds.

### F. file.gcount()

**Purpose:** Returns the number of characters extracted by the last unformatted input operation.

Example:

```cpp
file.read(buf, PAGE_SIZE);

if (file.gcount() == PAGE_SIZE) {
    // Complete page was read
}
```

Useful for checking whether the entire page was read.

### G. file.flush()

**Purpose:** Pushes pending output from the C++ stream to the underlying file.

```cpp
file.flush();
```

Useful after writing a page. It does not by itself guarantee physical durability against sudden power failure.

### H. file.clear()

**Purpose:** Resets the stream's error state flags.

```cpp
file.clear();
```

Does not erase file contents or move the file pointer.

Useful after reaching EOF or encountering a stream error before attempting another operation.

---

## 4. Pointer and Address Rules for These Functions

Consider:

```cpp
int x = 10;
int* p = &x;
char buf[4096];
Row r;
```

| Expression | Meaning |
|---|---|
| `x` | Actual integer value |
| `&x` | Address of x |
| `p` | Address stored in pointer p |
| `*p` | Value at the address stored in p |
| `r` | Row object |
| `&r` | Address of Row object |
| `buf` | Pointer to first element in most expressions |
| `&buf[0]` | Address of first element |
| `&buf` | Address of entire array |

### Common function arguments

```cpp
memcpy(buf, &r, sizeof(Row));
```
Object source requires its address.

```cpp
memcpy(&r, buf, sizeof(Row));
```
Copies bytes into the Row object.

```cpp
fill(buf, buf + PAGE_SIZE, 0);
```
Array name decays into a pointer to its first element.

```cpp
file.read(buf, PAGE_SIZE);
```
Array name provides the writable buffer address.

```cpp
file.write(buf, PAGE_SIZE);
```
Array name provides the source buffer address.

---

## 5. Important C++ Type Conversions

### static_cast

Converts a value from one type to another.

```cpp
static_cast<uint32_t>(value);
```

Example from the database:

```cpp
static_cast<std::streamoff>(pageNum) * PAGE_SIZE
```

Converts the page number before calculating a file offset, avoiding 32-bit multiplication overflow on platforms where `streamoff` is wider.

### reinterpret_cast

Reinterprets a pointer or value through another type.

```cpp
const unsigned char* b =
    reinterpret_cast<const unsigned char*>(buf);
```

Used in `getU32()` to access the same buffer as unsigned bytes (0–255).

It does not change the underlying bytes.

### Difference

- `static_cast`: Converts a value.
- `reinterpret_cast`: Reinterprets a pointer or value.
- `memcpy`: Copies bytes between memory locations.

---

## 6. Quick Revision Table

| Function | Main purpose |
|---|---|
| memcpy() | Copy bytes |
| memset() | Set bytes to a value |
| memcmp() | Compare bytes |
| memmove() | Copy overlapping memory safely |
| std::fill() | Fill an element range |
| std::copy() | Copy an element range |
| file.read() | File → RAM |
| file.write() | RAM → File |
| seekg() | Move read pointer |
| seekp() | Move write pointer |
| tellg() | Get read position |
| gcount() | Get number of bytes read |
| flush() | Push pending output |
| clear() | Reset stream error flags |

## 7. Database Project Examples

```cpp
// Initialize a page buffer
std::fill(buf, buf + PAGE_SIZE, 0);

// Copy a Row into a page
std::memcpy(buf + rowOffset(n), &r, sizeof(Row));

// Extract a Row from a page
std::memcpy(&r, buf + rowOffset(i), sizeof(Row));

// Store an integer as four bytes
putU32(buf, META_ROW_COUNT_OFFSET, meta.rowCount);

// Reconstruct an integer from four bytes
meta.rowCount = getU32(buf, META_ROW_COUNT_OFFSET);

// Read a complete page
pager.readPage(1, buf);

// Write a complete page
pager.writePage(1, buf);
```

**Core principle:** Understand whether a function expects an object, an address, a range of elements, or a number of bytes before passing its arguments.