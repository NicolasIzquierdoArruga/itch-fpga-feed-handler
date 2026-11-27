#pragma once              // include guard

#include <cstddef>    // size_t
#include <cstdint>    // uint8_t
#include <istream>    // std::istream 
#include <fstream>
#include <iostream>

// Computed stock
inline constexpr uint16_t TOT_LOCATE = 7876;   // TOT, from its Stock Directory (R) message

// Byte offsets from the start of the message (the type byte is offset 0),
// as given in the "Offset" column of the ITCH 5.0 spec. The 2-byte file
// length prefix is not part of the message and is not counted here.
namespace itch {
    // Common header: same offsets in A, E, X and D (spec 1.3.1, 1.4.1, 1.4.3, 1.4.4).
    inline constexpr size_t OFF_TYPE      = 0;   // 1 byte
    inline constexpr size_t OFF_LOCATE    = 1;   // 2 bytes
    inline constexpr size_t OFF_TRACKING  = 3;   // 2 bytes
    inline constexpr size_t OFF_TIMESTAMP = 5;   // 6 bytes
    inline constexpr size_t OFF_ORDER_REF = 11;  // 8 bytes

    namespace add {          // 'A', spec 1.3.1
        inline constexpr uint8_t  TYPE       = 'A';
        inline constexpr uint16_t LEN        = 36;
        inline constexpr size_t   OFF_SIDE   = 19;  // 1 byte
        inline constexpr size_t   OFF_SHARES = 20;  // 4 bytes
        inline constexpr size_t   OFF_STOCK  = 24;  // 8 bytes
        inline constexpr size_t   OFF_PRICE  = 32;  // 4 bytes
    }

    namespace exe {          // 'E', spec 1.4.1
        inline constexpr uint8_t  TYPE          = 'E';
        inline constexpr uint16_t LEN           = 31;
        inline constexpr size_t   OFF_EXSHARES  = 19;  // 4 bytes
        inline constexpr size_t   OFF_MATCHN    = 23;  // 8 bytes
    }

    namespace can {          // 'X', spec 1.4.3
        inline constexpr uint8_t  TYPE          = 'X';
        inline constexpr uint16_t LEN           = 23;
        inline constexpr size_t   OFF_CANCEL    = 19;  // 4 bytes
    }

    // Delete has only the common header fields
    namespace del {          // 'D', spec 1.4.4
        inline constexpr uint8_t     TYPE = 'D';
        inline constexpr uint16_t LEN  = 19;
    }
}

// Struct for decoded ITCH messages
struct ItchMessage {
    uint8_t message_type        = 0;
    uint16_t stock_locate       = 0;
    uint16_t tracking_number    = 0;
    uint64_t timestamp          = 0; // timestamp is 6 bytes long, uint48_t doesn't exist
    uint64_t order_reference    = 0;
    uint8_t buy_sell_indicator  = 0; // 'B' for buy, 'S' for sell
    uint32_t shares             = 0;
    uint64_t stock              = 0; // 8 characters = 64 bits
    uint32_t price              = 0;
    uint32_t executed_shares    = 0;
    uint64_t match_number       = 0;
    uint32_t canceled           = 0;
};

// 2 bytes, big-endian
inline uint16_t read_be16(const uint8_t* p) {
    return (uint16_t(p[0]) << 8) | uint16_t(p[1]);
}

// 4 bytes, big-endian
inline uint32_t read_be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

// 6 bytes, big-endian
inline uint64_t read_be48(const uint8_t* p) {
    return (uint64_t(p[0]) << 40) | (uint64_t(p[1]) << 32) | (uint64_t(p[2]) << 24) | (uint64_t(p[3]) << 16) | 
    (uint64_t(p[4]) << 8) | uint64_t(p[5]);
}

// 8 bytes, big-endian
inline uint64_t read_be64(const uint8_t* p) {
    return (uint64_t(p[0]) << 56) | (uint64_t(p[1]) << 48) | (uint64_t(p[2]) << 40) | (uint64_t(p[3]) << 32) |
           (uint64_t(p[4]) << 24) | (uint64_t(p[5]) << 16) | (uint64_t(p[6]) << 8) | uint64_t(p[7]);
}

inline void write_be16(uint8_t* p, uint16_t v) {
    p[0] = uint8_t((v >>  8) & 0xFF);
    p[1] = uint8_t(v         & 0xFF);
}

bool read_and_check(std::ifstream& file, uint8_t* buf, size_t size);

bool decode(const uint8_t* buf, uint16_t len, ItchMessage& out);

