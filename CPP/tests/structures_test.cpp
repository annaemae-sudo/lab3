#include "test_framework.h"
#include "structures/array.h"
#include "structures/slist.h"
#include "structures/dlist.h"
#include "structures/queue.h"
#include "structures/stack.h"
#include "structures/tree.h"
#include "structures/hash_table.h"
#include "structures/hashtable_dynamic.h"
#include "storage/serialization.h"
#include "storage/binary_io.h"
#include <sstream>
#include <limits>
#include <type_traits>
#include <functional>
#include <map>

// Перехват консольного вывода для проверки команд execute/print.
class Capture {
private:
    ostringstream stream;
    streambuf* previous;
public:
    Capture() : previous(cout.rdbuf(stream.rdbuf())) {}
    ~Capture() { cout.rdbuf(previous); }
    string str() const { return stream.str(); }
    void reset() { stream.str(""); stream.clear(); }
};

void command(IStructure& s, const vector<string>& tokens) {
    s.execute(tokens[0], tokens);
}

string snapshot(const IStructure& s) {
    ostringstream out(ios::binary);
    saveBinary(s, out);
    return out.str();
}

void restore(IStructure& target, const string& bytes) {
    istringstream in(bytes, ios::binary);
    loadBinary(target, in);
}

TEST(Array, BasicOperations) {
    Array a;
    EXPECT_EQ(a.length(), 0);
    EXPECT_EQ(a.get(0), "ERROR");
    a.insertEnd("first");
    a.insertEnd("second");
    a.insertAt(1, "middle");
    a.insertAt(0, "head");
    a.insertAt(4, "tail");
    EXPECT_EQ(a.length(), 5);
    EXPECT_EQ(a.get(0), "head");
    EXPECT_EQ(a.get(2), "middle");
    EXPECT_EQ(a.get(4), "tail");
    a.set(2, "changed");
    EXPECT_EQ(a.get(2), "changed");
    a.removeAt(2);
    a.removeAt(3);
    EXPECT_EQ(a.length(), 3);
    EXPECT_EQ(a.get(2), "second");
}

TEST(Array, InvalidIndices) {
    Capture cap;
    Array a;
    a.insertAt(-1, "bad");
    a.insertAt(2, "bad");
    a.removeAt(-1);
    a.removeAt(0);
    a.set(-1, "bad");
    a.set(0, "bad");
    EXPECT_EQ(a.get(-1), "ERROR");
    EXPECT_EQ(a.length(), 0);
    EXPECT_TRUE(cap.str().find("Index out of range") != string::npos);
}

TEST(Array, Commands) {
    Capture cap;
    Array a;
    command(a, {"MPUSH", "a", "x"});
    command(a, {"MPUSH", "a", "0", "y"});
    command(a, {"MSET", "a", "1", "z"});
    command(a, {"MGET", "a", "1"});
    command(a, {"MLEN", "a"});
    EXPECT_EQ(cap.str(), "z\n2\n");
    command(a, {"MDEL", "a", "0"});
    a.print();
    EXPECT_EQ(a.get(0), "z");
    command(a, {"MPUSH", "a"});
    command(a, {"MGET", "a"});
    command(a, {"MSET", "a"});
    command(a, {"MDEL", "a"});
    EXPECT_TRUE(cap.str().find("Array[1]: z") != string::npos);
    EXPECT_TRUE(cap.str().find("missing") != string::npos);
}

template <class List>
void checkListOperations() {
    List l;
    EXPECT_EQ(l.get(0), "ERROR");
    EXPECT_EQ(l.get(-1), "ERROR");
    EXPECT_FALSE(l.contains("a"));
    l.insertBefore("a", "b");
    l.insertAfter("a", "b");
    l.remove("a");
    l.removeBefore("a");
    l.removeAfter("a");
    l.insertHead("b");
    l.insertHead("a");
    l.insertTail("d");
    l.insertAfter("b", "c");
    l.insertBefore("a", "head");
    l.insertBefore("c", "extra");
    l.insertBefore("missing", "no");
    l.insertAfter("d", "tail");
    EXPECT_EQ(l.get(0), "head");
    EXPECT_EQ(l.get(4), "c");
    EXPECT_EQ(l.get(6), "tail");
    EXPECT_FALSE(l.contains("no"));
    EXPECT_TRUE(l.contains("extra"));
    l.removeBefore("c"); // extra
    l.removeAfter("c"); // d
    l.removeBefore("a"); // head
    l.removeAfter("missing");
    l.removeBefore("missing");
    l.removeBefore("a");
    l.removeAfter("tail");
    l.remove("tail");
    l.remove("a");
    l.remove("missing");
    EXPECT_EQ(l.get(0), "b");
    EXPECT_EQ(l.get(1), "c");
    EXPECT_EQ(l.get(2), "ERROR");
    l.remove("b");
    l.remove("c");
    l.removeBefore("c");
    l.insertTail("new");
    EXPECT_EQ(l.get(0), "new");
}

TEST(SList, LinkedOperations) {
    checkListOperations<SList>();
    SList l;
    l.insertTail("a");
    l.insertTail("b");
    EXPECT_EQ(l.getAllKeys(), (vector<string>{"a","b"}));
    l.removeAfter("a");
    l.insertAfter("a", "c");
    EXPECT_EQ(l.getAllKeys(), (vector<string>{"a","c"}));
}

TEST(DList, LinkedOperations) {
    checkListOperations<DList>();
    DList l;
    EXPECT_EQ(l.getTail(), "");
    l.insertTail("a");
    l.insertHead("b");
    EXPECT_EQ(l.getTail(), "a");
    l.removeAfter("b");
    EXPECT_EQ(l.getTail(), "b");
    l.clear();
    EXPECT_EQ(l.getTail(), "");
    EXPECT_FALSE(l.contains("b"));
    l.insertTail("x");
    EXPECT_EQ(l.get(0), "x");
}

template<class List>
void checkListCommands(const string& prefix) {
    Capture cap;
    List l;
    command(l, {prefix+"PUSH", "l"});
    command(l, {prefix+"PUSH", "l", "HEAD", "a"});
    command(l, {prefix+"PUSH", "l", "TAIL", "b"});
    command(l, {prefix+"PUSH", "l", "AFTER", "a", "x"});
    command(l, {prefix+"PUSH", "l", "BEFORE", "b", "y"});
    command(l, {prefix+"DEL", "l", "AFTER", "a"});
    command(l, {prefix+"DEL", "l", "BEFORE", "b"});
    command(l, {prefix+"PUSH", "l", "AFTER", "b", "c"});
    command(l, {prefix+"DEL", "l", "c", "unused"});
    command(l, {prefix+"GET", "l", "1"});
    command(l, {prefix+"DEL", "l", "a"});
    command(l, {prefix+"GET", "l"});
    command(l, {prefix+"DEL", "l"});
    l.print();
    EXPECT_EQ(l.get(0), "b");
    EXPECT_TRUE(cap.str().find("b\n") != string::npos);
    EXPECT_TRUE(cap.str().find("missing") != string::npos);
}

TEST(SList, Commands) { checkListCommands<SList>("F"); }
TEST(DList, Commands) { checkListCommands<DList>("L"); }

TEST(Stack, LIFO) {
    Stack s;
    EXPECT_EQ(s.remove(), "EMPTY");
    s.insert("first");
    s.insert("second");
    EXPECT_EQ(s.remove(), "second");
    EXPECT_EQ(s.remove(), "first");
    EXPECT_EQ(s.remove(), "EMPTY");
}

TEST(Queue, FIFO) {
    Queue q;
    EXPECT_EQ(q.remove(), "EMPTY");
    q.insert("first");
    q.insert("second");
    EXPECT_EQ(q.remove(), "first");
    EXPECT_EQ(q.remove(), "second");
    q.insert("third");
    EXPECT_EQ(q.remove(), "third");
    EXPECT_EQ(q.remove(), "EMPTY");
}

template<class Structure>
void checkLinearCommands(const string& prefix) {
    Capture cap;
    Structure s;
    command(s, {prefix+"PUSH", "s"});
    command(s, {prefix+"PUSH", "s", "value"});
    s.print();
    command(s, {prefix+"POP", "s"});
    command(s, {prefix+"POP", "s"});
    EXPECT_TRUE(cap.str().find("missing") != string::npos);
    EXPECT_TRUE(cap.str().find("value\nEMPTY\n") != string::npos);
}

TEST(Stack, Commands) { checkLinearCommands<Stack>("S"); }
TEST(Queue, Commands) { checkLinearCommands<Queue>("Q"); }

TEST(Tree, CompleteTree) {
    CompleteTree t;
    EXPECT_TRUE(t.isComplete());
    EXPECT_FALSE(t.search(0));
    for (int i = 1; i <= 8; ++i) t.insert(i);
    EXPECT_EQ(t.length(), 8);
    EXPECT_EQ(t.values(), (vector<int>{1,2,3,4,5,6,7,8}));
    EXPECT_TRUE(t.isComplete());
    EXPECT_TRUE(t.search(8));
    EXPECT_TRUE(t.search(3));
    EXPECT_FALSE(t.search(123));
}

TEST(Tree, CommandsAndSnake) {
    Capture cap;
    CompleteTree t;
    t.print();
    t.printSnake();
    command(t, {"TGET", "t"});
    command(t, {"TINSERT", "t"});
    for (int i=1;i<=7;++i) command(t, {"TINSERT","t",to_string(i)});
    command(t, {"TGET", "t", "5"});
    command(t, {"TGET", "t", "999"});
    command(t, {"TCHECK", "t"});
    EXPECT_TRUE(cap.str().find("TRUE\nFALSE\nTRUE") != string::npos);
    cap.reset();
    command(t, {"TSNAKE", "t"});
    EXPECT_EQ(cap.str(), "1\n3 - 2\n4 - 5 - 6 - 7\n");
    cap.reset();
    t.print();
    EXPECT_EQ(cap.str(), "Tree (levels): 1 2 3 4 5 6 7 \n");
}

template<class Hash>
void checkMap() {
    Hash map(2);
    string value = "unchanged";
    EXPECT_FALSE(map.contains("missing"));
    EXPECT_FALSE(map.get("missing", value));
    EXPECT_FALSE(map.remove("missing"));
    map.put("a", "1");
    map.put("b", "2");
    map.put("a", "new");
    map.put("key: часть", "value with spaces");
    EXPECT_EQ(map.getSize(), 3);
    EXPECT_TRUE(map.get("a", value));
    EXPECT_EQ(value, "new");
    EXPECT_TRUE(map.get("key: часть", value));
    EXPECT_EQ(value, "value with spaces");
    EXPECT_TRUE(map.remove("b"));
    EXPECT_FALSE(map.contains("b"));
    EXPECT_FALSE(map.remove("b"));
    EXPECT_EQ(map.getSize(), 2);
    map.clear();
    EXPECT_EQ(map.getSize(), 0);
    EXPECT_FALSE(map.contains("a"));
}

TEST(Chaining, CollisionAndUpdate) {
    checkMap<HashMapChaining>();
    HashMapChaining map(1); // все ключи попадают в одну цепочку
    for (int i=0;i<30;++i) map.put(to_string(i), "value");
    EXPECT_EQ(map.getAllKeys().size(), 30u);
    EXPECT_TRUE(map.remove("10"));
    EXPECT_TRUE(map.contains("9"));
    EXPECT_TRUE(map.contains("11"));
}

TEST(Cuckoo, ResizeAndNoDataLoss) {
    checkMap<HashMapCuckoo>();
    HashMapCuckoo map(1);
    for (int i=0;i<150;++i) map.put("k"+to_string(i), to_string(i));
    EXPECT_EQ(map.getSize(), 150);
    EXPECT_TRUE(map.getCapacity() > 1);
    for (int i=0;i<150;++i) {
        string value;
        EXPECT_TRUE(map.get("k"+to_string(i), value));
        EXPECT_EQ(value, to_string(i));
    }
    for (int i=0;i<150;++i) EXPECT_TRUE(map.remove("k"+to_string(i)));
    EXPECT_EQ(map.getSize(), 0);
}

TEST(Cuckoo, CycleWithIdenticalPositions) {
    // Подбираем три ключа с одинаковыми парой индексов.
    // Два места заняты, третья запись должна сохраниться в резерве.
    constexpr int cap = 8;
    map<pair<size_t,size_t>, vector<string>> groups;
    vector<string> keys;
    for (int i=0;i<1000;++i) {
        const string key = "collision-" + to_string(i);
        const size_t h = hash<string>{}(key);
        auto& group = groups[{h % cap, (h / cap + 1) % cap}];
        group.push_back(key);
        if (group.size() == 3) { keys = group; break; }
    }
    EXPECT_EQ(keys.size(),3u);
    HashMapCuckoo table(cap);
    for (unsigned i=0;i<keys.size();++i) table.put(keys[i],to_string(i));
    EXPECT_EQ(table.getSize(),3);
    for (unsigned i=0;i<keys.size();++i) {
        string val;
        EXPECT_TRUE(table.get(keys[i],val));
        EXPECT_EQ(val,to_string(i));
    }
    HashMapCuckoo restored(cap);
    restore(restored,snapshot(table));
    for (const string& key : keys) EXPECT_TRUE(restored.contains(key));
    // Не удаляем другие записи, пока не проверили все ключи.
    for (const string& key : keys) EXPECT_TRUE(table.remove(key));
    EXPECT_EQ(table.getSize(),0);
}

template <class Hash>
void checkHashCommands(const string& prefix) {
    Capture cap;
    Hash map(4);
    command(map, {prefix+"_SET", "h", "x", "value"});
    command(map, {prefix+"_GET", "h", "x"});
    command(map, {prefix+"_GET", "h", "not"});
    map.print();
    command(map, {prefix+"_DEL", "h", "x"});
    command(map, {prefix+"_DEL", "h", "x"});
    EXPECT_TRUE(cap.str().find("value\nNOT_FOUND\n") != string::npos);
    EXPECT_TRUE(cap.str().find("x=value") != string::npos);
    EXPECT_TRUE(cap.str().find("TRUE\nFALSE\n") != string::npos);
    command(map, {prefix+"_SET", "h", "x", "y"});
    command(map, {prefix+"_CLEAR", "h"});
    EXPECT_EQ(map.getSize(), 0);
}

TEST(Chaining, Commands) { checkHashCommands<HashMapChaining>("H1"); }
TEST(Cuckoo, Commands) { checkHashCommands<HashMapCuckoo>("H2"); }

TEST(DynamicHash, ResizeAndDuplicates) {
    HashTableDynamic h;
    const int initial = h.getCapacity();
    h.add("кириллица");
    h.add("кириллица");
    EXPECT_TRUE(h.contains("кириллица"));
    for (int i=0; i<70; ++i) h.add("key-" + to_string(i));
    EXPECT_EQ(h.getSize(), 71);
    EXPECT_TRUE(h.getCapacity() > initial);
    for (int i=0; i<70; ++i) EXPECT_TRUE(h.contains("key-" + to_string(i)));
    h.remove("кириллица");
    h.remove("missing");
    EXPECT_FALSE(h.contains("кириллица"));
    EXPECT_EQ(h.getSize(), 70);
}

TEST(DynamicHash, Commands) {
    Capture cap;
    HashTableDynamic h;
    command(h, {"DADD","d"});
    command(h, {"DDEL","d"});
    command(h, {"DGET","d"});
    command(h, {"DADD","d","a"});
    command(h, {"DGET","d","a"});
    h.print();
    command(h, {"DDEL","d","a"});
    command(h, {"DGET","d","a"});
    EXPECT_TRUE(cap.str().find("TRUE\nHashTable") != string::npos);
    EXPECT_TRUE(cap.str().find("FALSE\n") != string::npos);
}

// Сериализация проверяется реальным восстановлением, а не только записью.
TEST(Binary, ArrayAndStrings) {
    Array a, b;
    a.insertEnd("hello world");
    a.insertEnd("");
    a.insertEnd(string("a\0b",3));
    b.insertEnd("old");
    restore(b, snapshot(a));
    EXPECT_EQ(b.length(), 3);
    EXPECT_EQ(b.get(0), "hello world");
    EXPECT_EQ(b.get(1), "");
    EXPECT_EQ(b.get(2), string("a\0b",3));
    EXPECT_EQ(snapshot(a), snapshot(b));
}

template <class List>
void listRoundTrip() {
    List a, b;
    a.insertTail("a b");
    a.insertTail("строка");
    b.insertHead("old");
    restore(b, snapshot(a));
    EXPECT_EQ(b.get(0), "a b");
    EXPECT_EQ(b.get(1), "строка");
    EXPECT_EQ(snapshot(a), snapshot(b));
}
TEST(Binary, SList) { listRoundTrip<SList>(); }
TEST(Binary, DList) { listRoundTrip<DList>(); }
TEST(Binary, Queue) {
    Queue a,b;
    a.insert("a b");
    a.insert("");
    b.insert("old");
    restore(b,snapshot(a));
    EXPECT_EQ(b.remove(),"a b");
    EXPECT_EQ(b.remove(),"");
    EXPECT_EQ(b.remove(),"EMPTY");
}
TEST(Binary, Stack) {
    Stack a,b;
    a.insert("bottom");
    a.insert("top value");
    b.insert("old");
    restore(b,snapshot(a));
    EXPECT_EQ(b.remove(),"top value");
    EXPECT_EQ(b.remove(),"bottom");
    EXPECT_EQ(b.remove(),"EMPTY");
}

TEST(Binary, Tree) {
    CompleteTree a,b;
    a.insert(-12);
    a.insert(0);
    a.insert(numeric_limits<int>::min());
    b.insert(123);
    restore(b,snapshot(a));
    EXPECT_EQ(a.values(),b.values());
    EXPECT_TRUE(b.isComplete());
    EXPECT_FALSE(b.search(123));
}

template <class Hash>
void mapRoundTrip() {
    Hash a(2),b(1);
    a.put("a","123");
    a.put("ключ: 2", "строка с пробелами");
    a.put("", "");
    b.put("old","old");
    restore(b,snapshot(a));
    EXPECT_EQ(b.getSize(),3);
    EXPECT_FALSE(b.contains("old"));
    string value;
    EXPECT_TRUE(b.get("ключ: 2",value));
    EXPECT_EQ(value,"строка с пробелами");
    EXPECT_TRUE(b.get("",value));
    EXPECT_EQ(value,"");
    EXPECT_TRUE(b.get("a",value));
    EXPECT_EQ(value,"123");
}
TEST(Binary, Chaining) { mapRoundTrip<HashMapChaining>(); }
TEST(Binary, Cuckoo) { mapRoundTrip<HashMapCuckoo>(); }
TEST(Binary, DynamicHash) {
    HashTableDynamic a,b;
    a.add("a b");
    a.add("кириллица");
    b.add("old");
    restore(b,snapshot(a));
    EXPECT_EQ(b.getSize(),2);
    EXPECT_TRUE(b.contains("a b"));
    EXPECT_TRUE(b.contains("кириллица"));
    EXPECT_FALSE(b.contains("old"));
}

TEST(Binary, EmptyAndHeader) {
    Array a,b;
    b.insertEnd("old");
    const string bytes = snapshot(a);
    EXPECT_EQ(bytes.substr(0,4),"LR3B");
    EXPECT_EQ(static_cast<unsigned char>(bytes[4]),1);
    EXPECT_EQ(bytes[5],'M');
    EXPECT_EQ(bytes.size(),10u);
    restore(b,bytes);
    EXPECT_EQ(b.length(),0);
}

TEST(Binary, InvalidInputDoesNotDestroyData) {
    Array a,b;
    a.insertEnd("kept");
    b.insertEnd("original");
    string bytes = snapshot(a);
    EXPECT_THROW(restore(b,"BAD!"),runtime_error);
    string bad = bytes;
    bad[4] = 9;
    EXPECT_THROW(restore(b,bad),runtime_error);
    Queue q;
    EXPECT_THROW(restore(q,bytes),runtime_error);
    EXPECT_THROW(restore(b,bytes.substr(0,7)),runtime_error);
    bytes.pop_back();
    EXPECT_THROW(restore(b,bytes),runtime_error);
    EXPECT_EQ(b.get(0),"original");
    EXPECT_EQ(b.length(),1);
}

TEST(Binary, LimitsAndStreamFailure) {
    ostringstream out(ios::binary);
    EXPECT_THROW(binary::writeCount(out,binary::maxCount+1u),length_error);
    binary::writeU32(out,binary::maxCount+1u);
    istringstream badCount(out.str(),ios::binary);
    EXPECT_THROW(binary::readCount(badCount),length_error);
    ostringstream strLen(ios::binary);
    binary::writeU32(strLen,binary::maxString+1u);
    istringstream badString(strLen.str(),ios::binary);
    EXPECT_THROW(binary::readString(badString),length_error);
    ostringstream failed;
    failed.setstate(ios::badbit);
    EXPECT_THROW(binary::writeU32(failed,1),runtime_error);
    Array a;
    EXPECT_THROW(saveBinary(a,failed),runtime_error);
    EXPECT_THROW(HashMapChaining(-1),invalid_argument);
    EXPECT_THROW(HashMapCuckoo(0),invalid_argument);
}

TEST(OOP, InterfaceAndType) {
    EXPECT_TRUE((is_abstract<IStructure>::value));
    EXPECT_FALSE((is_copy_constructible<Stack>::value));
    Array a; SList f; DList l; Stack s; Queue q; CompleteTree t;
    HashMapChaining h; HashMapCuckoo c; HashTableDynamic d;
    vector<IStructure*> objects{&a,&f,&l,&s,&q,&t,&h,&c,&d};
    string types;
    for (const auto* object : objects) types += object->getType();
    EXPECT_EQ(types,"MFLSQTHCD");
}
