#pragma once
#include <cstddef>
#include <cstdint>

inline void putU32(char* buf, size_t off, uint32_t v) {
    buf[off]     = static_cast<char>(v & 0xFF);
    buf[off + 1] = static_cast<char>((v >> 8) & 0xFF);
    buf[off + 2] = static_cast<char>((v >> 16) & 0xFF);
    buf[off + 3] = static_cast<char>((v >> 24) & 0xFF);
}

inline uint32_t getU32(const char* buf, size_t off) {
    const unsigned char* b = reinterpret_cast<const unsigned char*>(buf);
    /*
    suppose 0x12345678 -->unsigned char now
    0x00000078
    0x00005600
    0x00340000
    0x12000000
    after converting to int 
    added with bitwise OR
    so now 0x12345678(uint32_t)
    */
    return static_cast<uint32_t>(b[off])
         | static_cast<uint32_t>(b[off + 1]) << 8
         | static_cast<uint32_t>(b[off + 2]) << 16
         | static_cast<uint32_t>(b[off + 3]) << 24;
}