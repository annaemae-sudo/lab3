#ifndef HASHTABLE_DYNAMIC_H
#define HASHTABLE_DYNAMIC_H

#include "istructure.h"
#include "slist.h"
#include <string>
#include <vector>
using namespace std;

class HashTableDynamic : public IStructure {
private:
    SList** table;
    int capacity;
    int size;

    int hashFunc(const string& key, int cap) const;
    void rehash();
    int nextPrime(int n) const;
    bool isPrime(int n) const;

public:
    HashTableDynamic();
    ~HashTableDynamic();

    int getSize() const { return size; }
    int getCapacity() const { return capacity; }
    void add(const string& key);
    void remove(const string& key);
    bool contains(const string& key) const;

    void print() override;
    void execute(const string& cmd, const vector<string>& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
};

#endif
