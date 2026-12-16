#ifndef BINARY_IO_H
#define BINARY_IO_H

#include <cstdint>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

// Формат: числа в little-endian; строки — длина в байтах и сами байты.
namespace binary {
constexpr std::uint32_t maxCount = 1000000;
constexpr std::uint32_t maxString = 16 * 1024 * 1024;

void writeU32(std::ostream& out, std::uint32_t value);
std::uint32_t readU32(std::istream& in);
void writeInt(std::ostream& out, int value);
int readInt(std::istream& in);
void writeString(std::ostream& out, const std::string& value);
std::string readString(std::istream& in);
void writeCount(std::ostream& out, std::size_t count);
std::uint32_t readCount(std::istream& in);
}
#endif
