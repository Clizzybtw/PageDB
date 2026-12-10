#pragma once
#include <cstdint> //for uint32_t
#include <cstddef>
constexpr uint32_t PAGE_SIZE = 4096; //constexpr--> determine size at compile time to determine buffer size here
constexpr char MAGIC[8] = "PRQE001"; // '\0' is the 8th byte
constexpr size_t META_MAGIC_OFFSET = 0;
constexpr size_t META_ROW_COUNT_OFFSET = 8;
constexpr size_t META_FREE_LIST_OFFSET = 12;
constexpr uint32_t NO_PAGE = 0;