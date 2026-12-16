#include "binary_io.h"
#include <limits>

namespace binary {

void writeU32(std::ostream& out, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        out.put(static_cast<char>((value >> shift) & 0xFFu));
    if (!out) throw std::runtime_error("Binary write failed");
}

std::uint32_t readU32(std::istream& in) {
    std::uint32_t value = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) {
        const int byte = in.get();
        if (byte == std::char_traits<char>::eof())
            throw std::runtime_error("Unexpected end of binary data");
        value |= static_cast<std::uint32_t>(byte) << shift;
    }
    return value;
}

void writeInt(std::ostream& out, int value) {
    static_assert(sizeof(int) == 4, "Expected 32-bit int");
    writeU32(out, static_cast<std::uint32_t>(value));
}

int readInt(std::istream& in) {
    const auto value = readU32(in);
    if (value <= static_cast<std::uint32_t>(std::numeric_limits<int>::max()))
        return static_cast<int>(value);
    return static_cast<int>(static_cast<std::int64_t>(value) - 4294967296LL);
}

void writeString(std::ostream& out, const std::string& value) {
    if (value.size() > maxString) throw std::length_error("String too long");
    writeU32(out, static_cast<std::uint32_t>(value.size()));
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
    if (!out) throw std::runtime_error("Binary write failed");
}

std::string readString(std::istream& in) {
    const auto length = readU32(in);
    if (length > maxString) throw std::length_error("String too long");
    std::string value(length, '\0');
    if (!in.read(value.data(), static_cast<std::streamsize>(length)))
        throw std::runtime_error("Unexpected end of string");
    return value;
}

void writeCount(std::ostream& out, std::size_t count) {
    if (count > maxCount) throw std::length_error("Too many elements");
    writeU32(out, static_cast<std::uint32_t>(count));
}

std::uint32_t readCount(std::istream& in) {
    const auto count = readU32(in);
    if (count > maxCount) throw std::length_error("Too many elements");
    return count;
}
}
