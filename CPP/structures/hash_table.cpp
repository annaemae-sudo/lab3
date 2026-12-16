#include "hash_table.h"
#include "storage/binary_io.h"
#include <functional>
#include <utility>

// Длина ключа устраняет неоднозначность у ключей, содержащих ':'.
namespace {
string pack(const string& key, const string& value) {
    return to_string(key.size()) + ":" + key + value;
}
pair<string, string> unpack(const string& item) {
    const auto pos = item.find(':');
    const auto length = stoul(item.substr(0, pos));
    return {item.substr(pos + 1, length), item.substr(pos + 1 + length)};
}

int checkedCapacity(int cap) {
    if (cap <= 0) throw invalid_argument("Capacity must be positive");
    return cap;
}
}

HashMapChaining::HashMapChaining(int cap)
    : capacity(checkedCapacity(cap)), size(0), buckets(new SList[capacity]) {}

int HashMapChaining::hashFunc(const string& key) const {
    return static_cast<int>(hash<string>{}(key) % static_cast<size_t>(capacity));
}

void HashMapChaining::put(const string& key, const string& value) {
    const int idx = hashFunc(key);
    for (const string& item : buckets[idx].getAllKeys()) {
        if (unpack(item).first == key) {
            buckets[idx].remove(item);
            buckets[idx].insertTail(pack(key, value));
            return;
        }
    }
    buckets[idx].insertTail(pack(key, value));
    ++size;
}

bool HashMapChaining::get(const string& key, string& value) const {
    const int idx = hashFunc(key);
    for (const string& item : buckets[idx].getAllKeys()) {
        const auto kv = unpack(item);
        if (kv.first == key) {
            value = kv.second;
            return true;
        }
    }
    return false;
}

bool HashMapChaining::remove(const string& key) {
    const int idx = hashFunc(key);
    for (const string& item : buckets[idx].getAllKeys()) {
        if (unpack(item).first == key) {
            buckets[idx].remove(item);
            --size;
            return true;
        }
    }
    return false;
}

bool HashMapChaining::contains(const string& key) const {
    string dummy;
    return get(key, dummy);
}

void HashMapChaining::clear() {
    buckets.reset(new SList[capacity]);
    size = 0;
}

vector<string> HashMapChaining::getAllKeys() const {
    vector<string> keys;
    for (int i = 0; i < capacity; ++i)
        for (const string& item : buckets[i].getAllKeys())
            keys.push_back(unpack(item).first);
    return keys;
}

void HashMapChaining::save(ostream& out) const {
    binary::writeCount(out, size);
    for (int i = 0; i < capacity; ++i)
        for (const string& item : buckets[i].getAllKeys()) {
            const auto kv = unpack(item);
            binary::writeString(out, kv.first);
            binary::writeString(out, kv.second);
        }
}

void HashMapChaining::load(istream& in) {
    HashMapChaining tmp(capacity);
    const auto count = binary::readCount(in);
    for (unsigned i = 0; i < count; ++i) {
        const string key = binary::readString(in);
        const string value = binary::readString(in);
        tmp.put(key, value);
    }
    buckets.swap(tmp.buckets);
    swap(size, tmp.size);
}

void HashMapChaining::print() {
    cout << "HashMapChaining: ";
    for (const auto& key : getAllKeys()) {
        string value;
        get(key, value);
        cout << key << "=" << value << " ";
    }
    cout << endl;
}

void HashMapChaining::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "H1_SET" && tokens.size() >= 4) put(tokens[2], tokens[3]);
    else if (cmd == "H1_GET" && tokens.size() >= 3) {
        string value;
        cout << (get(tokens[2], value) ? value : "NOT_FOUND") << endl;
    } else if (cmd == "H1_DEL" && tokens.size() >= 3)
        cout << (remove(tokens[2]) ? "TRUE" : "FALSE") << endl;
    else if (cmd == "H1_CLEAR") clear();
}

char HashMapChaining::getType() const { return 'H'; }

// Кукушка: ограничиваем число вытеснений, не теряя ни одного элемента.
// При цикле сохраняем вытесненную запись в резерв, а при росте перехешируем.
HashMapCuckoo::HashMapCuckoo(int cap)
    : capacity(checkedCapacity(cap)), size(0), table1(capacity), table2(capacity) {}

int HashMapCuckoo::hash1(const string& key) const {
    return static_cast<int>(hash<string>{}(key) % static_cast<size_t>(capacity));
}

int HashMapCuckoo::hash2(const string& key) const {
    return static_cast<int>((hash<string>{}(key) / static_cast<size_t>(capacity) + 1) %
                            static_cast<size_t>(capacity));
}

const HashMapCuckoo::Entry* HashMapCuckoo::find(const string& key) const {
    const Entry& first = table1[hash1(key)];
    if (first.used && first.key == key) return &first;
    const Entry& second = table2[hash2(key)];
    if (second.used && second.key == key) return &second;
    for (const Entry& entry : overflow)
        if (entry.key == key) return &entry;
    return nullptr;
}

void HashMapCuckoo::place(Entry entry) {
    for (int loop = 0; loop < 64; ++loop) {
        Entry& first = table1[hash1(entry.key)];
        if (!first.used) { first = std::move(entry); return; }
        swap(entry, first);
        Entry& second = table2[hash2(entry.key)];
        if (!second.used) { second = std::move(entry); return; }
        swap(entry, second);
    }
    // Цикл вытеснений: запись остаётся доступной для поиска и удаления.
    overflow.push_back(std::move(entry));
}

vector<HashMapCuckoo::Entry> HashMapCuckoo::entries() const {
    vector<Entry> result;
    for (const Entry& entry : table1) if (entry.used) result.push_back(entry);
    for (const Entry& entry : table2) if (entry.used) result.push_back(entry);
    for (const Entry& entry : overflow) result.push_back(entry);
    return result;
}

void HashMapCuckoo::rehash() {
    auto old = entries();
    capacity *= 2;
    table1.assign(capacity, Entry{});
    table2.assign(capacity, Entry{});
    overflow.clear();
    for (Entry& entry : old) place(std::move(entry));
}

void HashMapCuckoo::put(const string& key, const string& value) {
    if (contains(key)) {
        // Удаляем найденную запись перед обновлением.
        remove(key);
    }
    if (size >= capacity * 0.9) rehash();
    place({key, value, true});
    ++size;
}

bool HashMapCuckoo::get(const string& key, string& value) const {
    const Entry* entry = find(key);
    if (!entry) return false;
    value = entry->value;
    return true;
}

bool HashMapCuckoo::remove(const string& key) {
    Entry& first = table1[hash1(key)];
    if (first.used && first.key == key) {
        first = Entry{};
        --size;
        return true;
    }
    Entry& second = table2[hash2(key)];
    if (second.used && second.key == key) {
        second = Entry{};
        --size;
        return true;
    }
    for (auto it = overflow.begin(); it != overflow.end(); ++it) {
        if (it->key == key) {
            overflow.erase(it);
            --size;
            return true;
        }
    }
    return false;
}

bool HashMapCuckoo::contains(const string& key) const {
    return find(key) != nullptr;
}

void HashMapCuckoo::clear() {
    table1.assign(capacity, Entry{});
    table2.assign(capacity, Entry{});
    overflow.clear();
    size = 0;
}

void HashMapCuckoo::save(ostream& out) const {
    binary::writeCount(out, size);
    for (const Entry& entry : entries()) {
        binary::writeString(out, entry.key);
        binary::writeString(out, entry.value);
    }
}

void HashMapCuckoo::load(istream& in) {
    HashMapCuckoo tmp(capacity);
    const auto count = binary::readCount(in);
    for (unsigned i = 0; i < count; ++i) {
        const string key = binary::readString(in);
        const string value = binary::readString(in);
        tmp.put(key, value);
    }
    swap(capacity, tmp.capacity);
    swap(size, tmp.size);
    table1.swap(tmp.table1);
    table2.swap(tmp.table2);
    overflow.swap(tmp.overflow);
}

void HashMapCuckoo::print() {
    cout << "HashMapCuckoo: ";
    for (const Entry& entry : entries()) cout << entry.key << "=" << entry.value << " ";
    cout << endl;
}

void HashMapCuckoo::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "H2_SET" && tokens.size() >= 4) put(tokens[2], tokens[3]);
    else if (cmd == "H2_GET" && tokens.size() >= 3) {
        string value;
        cout << (get(tokens[2], value) ? value : "NOT_FOUND") << endl;
    } else if (cmd == "H2_DEL" && tokens.size() >= 3)
        cout << (remove(tokens[2]) ? "TRUE" : "FALSE") << endl;
    else if (cmd == "H2_CLEAR") clear();
}

char HashMapCuckoo::getType() const { return 'C'; }
