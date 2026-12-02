#include <array>
#include <charconv>
#include <cinttypes>
#include <cstdio>
#include <string>
#include <string_view>

using u64 = std::uint64_t;
using u32 = std::uint32_t;
using RoundKeys = std::array<u64, 16>;

// Các bảng DES đánh số từ 1, bắt đầu từ bit cao nhất của khối.
constexpr int IP[64] = {
    58,50,42,34,26,18,10,2, 60,52,44,36,28,20,12,4,
    62,54,46,38,30,22,14,6, 64,56,48,40,32,24,16,8,
    57,49,41,33,25,17, 9,1, 59,51,43,35,27,19,11,3,
    61,53,45,37,29,21,13,5, 63,55,47,39,31,23,15,7};
constexpr int FP[64] = {
    40,8,48,16,56,24,64,32, 39,7,47,15,55,23,63,31,
    38,6,46,14,54,22,62,30, 37,5,45,13,53,21,61,29,
    36,4,44,12,52,20,60,28, 35,3,43,11,51,19,59,27,
    34,2,42,10,50,18,58,26, 33,1,41, 9,49,17,57,25};
constexpr int E[48] = {
    32, 1, 2, 3, 4, 5,  4, 5, 6, 7, 8, 9,
     8, 9,10,11,12,13, 12,13,14,15,16,17,
    16,17,18,19,20,21, 20,21,22,23,24,25,
    24,25,26,27,28,29, 28,29,30,31,32, 1};
constexpr int P[32] = {
    16, 7,20,21,29,12,28,17,  1,15,23,26, 5,18,31,10,
     2, 8,24,14,32,27, 3, 9, 19,13,30, 6,22,11, 4,25};
constexpr int PC1[56] = {
    57,49,41,33,25,17, 9,  1,58,50,42,34,26,18,
    10, 2,59,51,43,35,27, 19,11, 3,60,52,44,36,
    63,55,47,39,31,23,15,  7,62,54,46,38,30,22,
    14, 6,61,53,45,37,29, 21,13, 5,28,20,12, 4};
constexpr int PC2[48] = {
    14,17,11,24, 1, 5,  3,28,15, 6,21,10,
    23,19,12, 4,26, 8, 16, 7,27,20,13, 2,
    41,52,31,37,47,55, 30,40,51,45,33,48,
    44,49,39,56,34,53, 46,42,50,36,29,32};
constexpr int SHIFTS[16] = {1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1};
constexpr int SBOX[8][4][16] = {
    {
        {14,  4, 13,  1,  2, 15, 11,  8,  3, 10,  6, 12,  5,  9,  0,  7},
        { 0, 15,  7,  4, 14,  2, 13,  1, 10,  6, 12, 11,  9,  5,  3,  8},
        { 4,  1, 14,  8, 13,  6,  2, 11, 15, 12,  9,  7,  3, 10,  5,  0},
        {15, 12,  8,  2,  4,  9,  1,  7,  5, 11,  3, 14, 10,  0,  6, 13}
    },
    {
        {15,  1,  8, 14,  6, 11,  3,  4,  9,  7,  2, 13, 12,  0,  5, 10},
        { 3, 13,  4,  7, 15,  2,  8, 14, 12,  0,  1, 10,  6,  9, 11,  5},
        { 0, 14,  7, 11, 10,  4, 13,  1,  5,  8, 12,  6,  9,  3,  2, 15},
        {13,  8, 10,  1,  3, 15,  4,  2, 11,  6,  7, 12,  0,  5, 14,  9}
    },
    {
        {10,  0,  9, 14,  6,  3, 15,  5,  1, 13, 12,  7, 11,  4,  2,  8},
        {13,  7,  0,  9,  3,  4,  6, 10,  2,  8,  5, 14, 12, 11, 15,  1},
        {13,  6,  4,  9,  8, 15,  3,  0, 11,  1,  2, 12,  5, 10, 14,  7},
        { 1, 10, 13,  0,  6,  9,  8,  7,  4, 15, 14,  3, 11,  5,  2, 12}
    },
    {
        { 7, 13, 14,  3,  0,  6,  9, 10,  1,  2,  8,  5, 11, 12,  4, 15},
        {13,  8, 11,  5,  6, 15,  0,  3,  4,  7,  2, 12,  1, 10, 14,  9},
        {10,  6,  9,  0, 12, 11,  7, 13, 15,  1,  3, 14,  5,  2,  8,  4},
        { 3, 15,  0,  6, 10,  1, 13,  8,  9,  4,  5, 11, 12,  7,  2, 14}
    },
    {
        { 2, 12,  4,  1,  7, 10, 11,  6,  8,  5,  3, 15, 13,  0, 14,  9},
        {14, 11,  2, 12,  4,  7, 13,  1,  5,  0, 15, 10,  3,  9,  8,  6},
        { 4,  2,  1, 11, 10, 13,  7,  8, 15,  9, 12,  5,  6,  3,  0, 14},
        {11,  8, 12,  7,  1, 14,  2, 13,  6, 15,  0,  9, 10,  4,  5,  3}
    },
    {
        {12,  1, 10, 15,  9,  2,  6,  8,  0, 13,  3,  4, 14,  7,  5, 11},
        {10, 15,  4,  2,  7, 12,  9,  5,  6,  1, 13, 14,  0, 11,  3,  8},
        { 9, 14, 15,  5,  2,  8, 12,  3,  7,  0,  4, 10,  1, 13, 11,  6},
        { 4,  3,  2, 12,  9,  5, 15, 10, 11, 14,  1,  7,  6,  0,  8, 13}
    },
    {
        { 4, 11,  2, 14, 15,  0,  8, 13,  3, 12,  9,  7,  5, 10,  6,  1},
        {13,  0, 11,  7,  4,  9,  1, 10, 14,  3,  5, 12,  2, 15,  8,  6},
        { 1,  4, 11, 13, 12,  3,  7, 14, 10, 15,  6,  8,  0,  5,  9,  2},
        { 6, 11, 13,  8,  1,  4, 10,  7,  9,  5,  0, 15, 14,  2,  3, 12}
    },
    {
        {13,  2,  8,  4,  6, 15, 11,  1, 10,  9,  3, 14,  5,  0, 12,  7},
        { 1, 15, 13,  8, 10,  3,  7,  4, 12,  5,  6, 11,  0, 14,  9,  2},
        { 7, 11,  4,  1,  9, 12, 14,  2,  0,  6, 10, 13, 15,  3,  5,  8},
        { 2,  1, 14,  7,  4, 10,  8, 13, 15, 12,  9,  0,  3,  5,  6, 11}
    }
};

template<std::size_t N>
u64 permute(u64 input, int width, const int (&table)[N]) {
    u64 output = 0;
    for (int position : table) {
        const u64 bit = (input >> (width - position)) & 1;
        output = (output << 1) | bit;
    }
    return output;
}

constexpr u32 MASK28 = 0x0fffffff;

u32 rotateLeft28(u32 value, int count) {
    return ((value << count) | (value >> (28 - count))) & MASK28;
}

void printBits(const std::string& label, u64 value, int width, int group) {
    std::printf("%-16s", label.c_str());
    for (int i = width - 1; i >= 0; --i) {
        std::putchar(((value >> i) & 1) ? '1' : '0');
        if (i != 0 && i % group == 0) std::putchar(' ');
    }
    std::putchar('\n');
}

void printHex(const std::string& label, u64 value, int digits) {
    std::printf("%-16s%0*" PRIX64 "\n", label.c_str(), digits, value);
}

RoundKeys keySchedule(u64 key) {
    const u64 cd = permute(key, 64, PC1);
    u32 c = static_cast<u32>(cd >> 28);
    u32 d = static_cast<u32>(cd & MASK28);
    RoundKeys keys{};

    std::puts("\nKhóa vòng");
    printBits("C0", c, 28, 4);
    printBits("D0", d, 28, 4);
    for (int i = 0; i < 16; ++i) {
        c = rotateLeft28(c, SHIFTS[i]);
        d = rotateLeft28(d, SHIFTS[i]);
        keys[i] = permute((static_cast<u64>(c) << 28) | d, 56, PC2);

        const std::string n = std::to_string(i + 1);
        std::putchar('\n');
        printBits("C" + n, c, 28, 4);
        printBits("D" + n, d, 28, 4);
        printBits("K" + n, keys[i], 48, 6);
        printHex("K" + n + " (hex)", keys[i], 12);
    }
    return keys;
}

u32 feistel(u32 right, u64 key) {
    const u64 expanded = permute(right, 32, E);
    const u64 mixed = expanded ^ key;
    u32 substituted = 0;
    for (int i = 0; i < 8; ++i) {
        const unsigned six = static_cast<unsigned>((mixed >> (42 - 6 * i)) & 0x3f);
        // Hai bit ngoài chọn hàng của S-box, bốn bit giữa chọn cột.
        const unsigned row = ((six >> 4) & 2) | (six & 1);
        const unsigned col = (six >> 1) & 0xf;
        substituted = (substituted << 4) | static_cast<u32>(SBOX[i][row][col]);
    }
    const u32 result = static_cast<u32>(permute(substituted, 32, P));
    printBits("  E(R)", expanded, 48, 6);
    printBits("  E(R) xor K", mixed, 48, 6);
    printBits("  S-box", substituted, 32, 4);
    printBits("  P(S-box)", result, 32, 4);
    return result;
}

enum class Direction { Encrypt, Decrypt };

u64 desBlock(u64 block, const RoundKeys& keys, Direction direction) {
    const u64 initial = permute(block, 64, IP);
    u32 left = static_cast<u32>(initial >> 32);
    u32 right = static_cast<u32>(initial);

    std::puts(direction == Direction::Encrypt ? "\nMã hóa" : "\nGiải mã");
    printHex("IP", initial, 16);
    printHex("L0", left, 8);
    printHex("R0", right, 8);
    for (int i = 0; i < 16; ++i) {
        const int k = (direction == Direction::Encrypt) ? i : 15 - i;
        std::printf("\nVòng %d (K%d)\n", i + 1, k + 1);
        const u32 nextRight = left ^ feistel(right, keys[k]);
        left = right;
        right = nextRight;

        const std::string n = std::to_string(i + 1);
        printHex("  L" + n, left, 8);
        printHex("  R" + n, right, 8);
    }

    // Sau vòng 16, ghép R16 trước L16 rồi mới hoán vị cuối.
    const u64 swapped = (static_cast<u64>(right) << 32) | left;
    const u64 result = permute(swapped, 64, FP);
    printHex("R16L16", swapped, 16);
    printHex("FP", result, 16);
    return result;
}

bool parseBlock(std::string_view hex, u64& block) {
    if (hex.size() != 16) return false;
    const char* last = hex.data() + hex.size();
    const auto result = std::from_chars(hex.data(), last, block, 16);
    return result.ec == std::errc{} && result.ptr == last;
}

bool runTest(const char* name, const char* keyHex, const char* ptHex, const char* expectedHex) {
    u64 key, plaintext, expected = 0;
    if (!parseBlock(keyHex, key) || !parseBlock(ptHex, plaintext) ||
        (expectedHex && !parseBlock(expectedHex, expected))) {
        std::fputs("DES cần đúng 16 chữ số hex (0-9, a-f, A-F) cho mỗi giá trị.\n", stderr);
        return false;
    }

    std::puts(name);
    printHex("Key:", key, 16);
    printHex("Plaintext:", plaintext, 16);
    const RoundKeys keys = keySchedule(key);
    const u64 ciphertext = desBlock(plaintext, keys, Direction::Encrypt);
    printHex("Ciphertext:", ciphertext, 16);
    const u64 recovered = desBlock(ciphertext, keys, Direction::Decrypt);
    printHex("Recovered:", recovered, 16);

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

    const bool grabbe = runTest("Ví dụ DES (Grabbe)", "133457799BBCDFF1", "0123456789ABCDEF", "85E813540F0AB405");
    const bool zeroCiphertext = runTest("Ví dụ DES có bản mã bằng 0", "0E329232EA6D0D73",
                                        "8787878787878787", "0000000000000000");
    return grabbe && zeroCiphertext ? 0 : 1;
}
