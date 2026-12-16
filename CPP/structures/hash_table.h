#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "istructure.h"
#include "slist.h"
#include <memory>
#include <vector>

// Метод цепочек: в каждом бакете собственный односвязный список.
class HashMapChaining : public IStructure {
private:
    int capacity;
    int size;
    std::unique_ptr<SList[]> buckets;
    int hashFunc(const string& key) const;

public:
    explicit HashMapChaining(int cap = 1000);
    void put(const string& key, const string& value);
    bool get(const string& key, string& value) const;
    bool remove(const string& key);
    bool contains(const string& key) const;
    int getSize() const { return size; }
    void clear();
    vector<string> getAllKeys() const;
    void print() override;
    void execute(const string& cmd, const vector<string>& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
};

// Две таблицы, две хеш-функции; вытеснение и сохранение при цикле.
class HashMapCuckoo : public IStructure {
private:
    struct Entry {
        string key;
        string value;
        bool used = false;
    };
    int capacity;
    int size;
    vector<Entry> table1;
    vector<Entry> table2;
    vector<Entry> overflow;
    int hash1(const string& key) const;
    int hash2(const string& key) const;
    const Entry* find(const string& key) const;
    void place(Entry entry);
    void rehash();
    vector<Entry> entries() const;

public:
    explicit HashMapCuckoo(int cap = 1000);
    void put(const string& key, const string& value);
    bool get(const string& key, string& value) const;
    bool remove(const string& key);
    bool contains(const string& key) const;
    int getSize() const { return size; }
    int getCapacity() const { return capacity; }
    void clear();
    void print() override;
    void execute(const string& cmd, const vector<string>& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
};

#endif
