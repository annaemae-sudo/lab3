#include "serialization.h"
#include "binary_io.h"
#include <cstring>

void saveBinary(const IStructure& object, std::ostream& out) {
    out.write("LR3B", 4);
    out.put(1); // Версия формата.
    out.put(object.getType());
    if (!out) throw std::runtime_error("Cannot write header");
    object.save(out);
}

void loadBinary(IStructure& object, std::istream& in) {
    char magic[4];
    if (!in.read(magic, 4) || std::memcmp(magic, "LR3B", 4) != 0)
        throw std::runtime_error("Incorrect file signature");
    if (in.get() != 1) throw std::runtime_error("Unknown file version");
    if (in.get() != object.getType()) throw std::runtime_error("Wrong structure type");
    object.load(in);
}
