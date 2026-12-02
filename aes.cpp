#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <string_view>

using Byte = std::uint8_t;
using Block = std::array<Byte, 16>;
using Row = std::array<Byte, 4>;
using State = std::array<Row, 4>;
using RoundKeys = std::array<Block, 11>;

constexpr Byte SBOX[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};
constexpr Byte RCON[10] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36};

constexpr std::array<Byte, 256> inverseSbox() {
    std::array<Byte, 256> inverse{};
    for (int i = 0; i < 256; ++i) {
        inverse[SBOX[i]] = static_cast<Byte>(i);
    }
    return inverse;
}
constexpr auto INV_SBOX = inverseSbox();

bool parseBlock(std::string_view hex, Block& block) {
    if (hex.size() != 2 * block.size()) return false;

    for (std::size_t i = 0; i < block.size(); ++i) {
        const char* first = hex.data() + 2 * i;
        const char* last = first + 2;
        const auto result = std::from_chars(first, last, block[i], 16);
        if (result.ec != std::errc{} || result.ptr != last) return false;
    }
    return true;
}

void printBlock(const char* label, const Block& block) {
    std::printf("%-16s", label);
    for (Byte value : block) {
        std::printf(" %02x", static_cast<unsigned>(value));
    }
    std::putchar('\n');
}

// Bốn byte liên tiếp trong một khối tạo thành một cột của state.
State toState(const Block& block) {
    State state{};
    for (int i = 0; i < 16; ++i) {
        state[i % 4][i / 4] = block[i];
    }
    return state;
}

Block fromState(const State& state) {
    Block block{};
    for (int i = 0; i < 16; ++i) {
        block[i] = state[i % 4][i / 4];
    }
    return block;
}

RoundKeys keyExpansion(const Block& key) {
    RoundKeys keys{};
    keys[0] = key;
    for (int round = 1; round <= 10; ++round) {
        const Block& prev = keys[round - 1];
        Block& next = keys[round];

        // RotWord, SubWord trên từ cuối của khóa trước, rồi XOR Rcon vào byte đầu.
        std::array<Byte, 4> word = {SBOX[prev[13]], SBOX[prev[14]], SBOX[prev[15]], SBOX[prev[12]]};
        word[0] ^= RCON[round - 1];
        for (int i = 0; i < 4; ++i) {
            next[i] = prev[i] ^ word[i];
        }
        for (int i = 4; i < 16; ++i) {
            next[i] = prev[i] ^ next[i - 4];
        }
    }
    return keys;
}

// Nhân với x trong GF(2^8). Khi bit cao bằng 1, rút gọn theo đa thức 0x11b.
Byte xtime(Byte value) {
    return static_cast<Byte>((value << 1) ^ ((value & 0x80) ? 0x1b : 0));
}

Byte gmul(Byte a, Byte b) {
    Byte product = 0;
    while (b != 0) {
        if (b & 1) product ^= a;
        a = xtime(a);
        b >>= 1;
    }
    return product;
}

void subBytes(State& state) {
    for (Row& row : state) {
        for (Byte& value : row) value = SBOX[value];
    }
}

void invSubBytes(State& state) {
    for (Row& row : state) {
        for (Byte& value : row) value = INV_SBOX[value];
    }
}

void shiftRows(State& state) {
    for (int r = 1; r < 4; ++r) {
        Row& row = state[r];
        std::rotate(row.begin(), row.begin() + r, row.end());
    }
}

void invShiftRows(State& state) {
    for (int r = 1; r < 4; ++r) {
        Row& row = state[r];
        std::rotate(row.begin(), row.end() - r, row.end());
    }
}

void mixColumns(State& state) {
    for (int c = 0; c < 4; ++c) {
        const Byte a0 = state[0][c], a1 = state[1][c];
        const Byte a2 = state[2][c], a3 = state[3][c];
        state[0][c] = gmul(a0, 2) ^ gmul(a1, 3) ^ a2 ^ a3;
        state[1][c] = a0 ^ gmul(a1, 2) ^ gmul(a2, 3) ^ a3;
        state[2][c] = a0 ^ a1 ^ gmul(a2, 2) ^ gmul(a3, 3);
        state[3][c] = gmul(a0, 3) ^ a1 ^ a2 ^ gmul(a3, 2);
    }
}

void invMixColumns(State& state) {
    for (int c = 0; c < 4; ++c) {
        const Byte a0 = state[0][c], a1 = state[1][c];
        const Byte a2 = state[2][c], a3 = state[3][c];
        state[0][c] = gmul(a0, 14) ^ gmul(a1, 11) ^ gmul(a2, 13) ^ gmul(a3, 9);
        state[1][c] = gmul(a0, 9)  ^ gmul(a1, 14) ^ gmul(a2, 11) ^ gmul(a3, 13);
        state[2][c] = gmul(a0, 13) ^ gmul(a1, 9)  ^ gmul(a2, 14) ^ gmul(a3, 11);
        state[3][c] = gmul(a0, 11) ^ gmul(a1, 13) ^ gmul(a2, 9)  ^ gmul(a3, 14);
    }
}

void addRoundKey(State& state, const Block& key) {
    for (int i = 0; i < 16; ++i) {
        state[i % 4][i / 4] ^= key[i];
    }
}

Block encrypt(const Block& plaintext, const RoundKeys& keys) {
    State state = toState(plaintext);
    std::puts("\nMã hóa");
    addRoundKey(state, keys[0]);
    std::puts("K0");
    printBlock("AddRoundKey", fromState(state));

    for (int round = 1; round <= 10; ++round) {
        std::printf("\nVòng %d (K%d)\n", round, round);
        printBlock("Start", fromState(state));
        subBytes(state);
        printBlock("SubBytes", fromState(state));
        shiftRows(state);
        printBlock("ShiftRows", fromState(state));
        if (round < 10) {
            mixColumns(state);
            printBlock("MixColumns", fromState(state));
        }
        addRoundKey(state, keys[round]);
        printBlock("AddRoundKey", fromState(state));
    }
    return fromState(state);
}

Block decrypt(const Block& ciphertext, const RoundKeys& keys) {
    State state = toState(ciphertext);
    std::puts("\nGiải mã\nK10");
    addRoundKey(state, keys[10]);
    printBlock("AddRoundKey", fromState(state));

    for (int k = 9; k >= 0; --k) {
        std::printf("\nVòng %d (K%d)\n", 10 - k, k);
        invShiftRows(state);
        printBlock("InvShiftRows", fromState(state));
        invSubBytes(state);
        printBlock("InvSubBytes", fromState(state));
        addRoundKey(state, keys[k]);
        printBlock("AddRoundKey", fromState(state));
        if (k != 0) {
            invMixColumns(state);
            printBlock("InvMixColumns", fromState(state));
        }
    }
    return fromState(state);
}

bool runTest(const char* name, const char* keyHex, const char* ptHex, const char* expectedHex) {
    Block key{}, plaintext{}, expected{};
    if (!parseBlock(keyHex, key) || !parseBlock(ptHex, plaintext) ||
        (expectedHex && !parseBlock(expectedHex, expected))) {
        std::fputs("AES-128 cần đúng 32 chữ số hex (0-9, a-f, A-F) cho mỗi giá trị.\n", stderr);
        return false;
    }

    std::puts(name);
    printBlock("Key:", key);
    printBlock("Plaintext:", plaintext);
    const RoundKeys keys = keyExpansion(key);
    std::puts("\nKhóa vòng");
    for (int k = 0; k <= 10; ++k) {
        char label[8];
        std::snprintf(label, sizeof label, "K%d", k);
        printBlock(label, keys[k]);
    }

    const Block ciphertext = encrypt(plaintext, keys);
    printBlock("Ciphertext:", ciphertext);
    const Block recovered = decrypt(ciphertext, keys);
    printBlock("Recovered:", recovered);

    const bool roundTrip = (recovered == plaintext);
    std::printf("Giải mã khớp bản rõ: %s\n", roundTrip ? "OK" : "SAI");
    if (!expectedHex) return roundTrip;

    const bool matches = (ciphertext == expected);
    std::printf("Khớp bản mã mẫu (%s): %s\n\n", expectedHex, matches ? "OK" : "SAI");
    return roundTrip && matches;
}

int main(int argc, char** argv) {
    if (argc == 3 || argc == 4) {
        const char* expected = (argc == 4) ? argv[3] : nullptr;
        return runTest("Vector tự chọn", argv[1], argv[2], expected) ? 0 : 1;
    }
    if (argc != 1) {
        std::fprintf(stderr, "Cách dùng: %s [key plaintext [ciphertext_mẫu]]\n", argv[0]);
        return 1;
    }

    const bool appendixB = runTest("FIPS 197 (2001), Appendix B",
                                   "2b7e151628aed2a6abf7158809cf4f3c", "3243f6a8885a308d313198a2e0370734",
                                   "3925841d02dc09fbdc118597196a0b32");
    const bool appendixC = runTest("FIPS 197 (2001), Appendix C.1",
                                   "000102030405060708090a0b0c0d0e0f", "00112233445566778899aabbccddeeff",
                                   "69c4e0d86a7b0430d8cdb78070b4c55a");
    return appendixB && appendixC ? 0 : 1;
}
