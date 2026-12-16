#ifndef SERIALIZATION_H
#define SERIALIZATION_H
#include "structures/istructure.h"

// Сохранение и восстановление объекта любого класса через общий интерфейс.
void saveBinary(const IStructure& object, std::ostream& out);
void loadBinary(IStructure& object, std::istream& in);
#endif
