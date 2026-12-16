#include "hashtable_dynamic.h"
#include "storage/binary_io.h"
#include <utility>
#include <iostream>
#include <vector>

using namespace std;

HashTableDynamic::HashTableDynamic() {
    capacity = 11; // Начинаем с простого числа
    size = 0;
    table = new SList*[capacity];
    for (int i = 0; i < capacity; ++i) {
        table[i] = new SList();
    }
}

HashTableDynamic::~HashTableDynamic() {
    for (int i = 0; i < capacity; ++i) {
        delete table[i];
    }
    delete[] table;
}

char HashTableDynamic::getType() const { return 'D'; }

int HashTableDynamic::hashFunc(const string& key, int cap) const {
    long long hash = 0;
    for (unsigned char c : key) {
        hash = (hash * 31 + c) % cap;
    }
    return hash;
}

bool HashTableDynamic::isPrime(int n) const {
    if (n <= 1) return false;
    for (int i = 2; i <= n / i; ++i) {
        if (n % i == 0) return false;
    }
    return true;
}

int HashTableDynamic::nextPrime(int n) const {
    if (n <= 1) return 2;
    int prime = n;
    bool found = false;
    while (!found) {
        prime++;
        if (isPrime(prime)) found = true;
    }
    return prime;
}

// РЕСТРУКТУРИЗАЦИЯ
void HashTableDynamic::rehash() {
    int oldCapacity = capacity;
    SList** oldTable = table;

    capacity = nextPrime(capacity * 2);
    table = new SList*[capacity];
    for (int i = 0; i < capacity; ++i) {
        table[i] = new SList();
    }

    for (int i = 0; i < oldCapacity; ++i) {
        vector<string> keys = oldTable[i]->getAllKeys();
        for (const string& key : keys) {
            int newIndex = hashFunc(key, capacity);
            table[newIndex]->insertTail(key);
        }
        delete oldTable[i];
    }
    delete[] oldTable;
}

void HashTableDynamic::add(const string& key) {
    if (contains(key)) return;

    if (size >= capacity * 0.9) {
        rehash();
    }

    int index = hashFunc(key, capacity);
    table[index]->insertTail(key);
    size++;
}

void HashTableDynamic::remove(const string& key) {
    int index = hashFunc(key, capacity);
    vector<string> keys = table[index]->getAllKeys();

    for (const string& k : keys) {
        if (k == key) {
            table[index]->remove(k);
            size--;
            return;
        }
    }
}

bool HashTableDynamic::contains(const string& key) const {
    int index = hashFunc(key, capacity);
    vector<string> keys = table[index]->getAllKeys();
    for (const string& k : keys) {
        if (k == key) return true;
    }
    return false;
}

void HashTableDynamic::print() {
    cout << "HashTable [size: " << size << ", capacity: " << capacity << "]: { ";
    for (int i = 0; i < capacity; ++i) {
        vector<string> keys = table[i]->getAllKeys();
        for (const string& k : keys) {
            cout << k << " ";
        }
    }
    cout << "}" << endl;
}

void HashTableDynamic::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "DADD") {
        if (tokens.size() < 3) return;
        add(tokens[2]);
    } else if (cmd == "DDEL") {
        if (tokens.size() < 3) return;
        remove(tokens[2]);
    } else if (cmd == "DGET") {
        if (tokens.size() < 3) return;
        cout << (contains(tokens[2]) ? "TRUE" : "FALSE") << endl;
    }
}

void HashTableDynamic::save(ostream& out) const {
    binary::writeCount(out, size);
    for (int i = 0; i < capacity; ++i)
        for (const string& key : table[i]->getAllKeys()) binary::writeString(out, key);
}

void HashTableDynamic::load(istream& in) {
    HashTableDynamic tmp;
    const auto count = binary::readCount(in);
    for (unsigned i = 0; i < count; ++i) tmp.add(binary::readString(in));
    swap(table, tmp.table);
    swap(capacity, tmp.capacity);
    swap(size, tmp.size);
}
