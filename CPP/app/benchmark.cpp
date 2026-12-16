#include "structures/array.h"
#include "structures/slist.h"
#include "structures/dlist.h"
#include "structures/queue.h"
#include "structures/stack.h"
#include "structures/tree.h"
#include "structures/hash_table.h"
#include "structures/hashtable_dynamic.h"
#include <algorithm>
#include <chrono>
#include <iomanip>

// Результаты — медиана пяти запусков, в наносекундах на операцию плюс создание структуры и подготовка входных строк не входят в замер.
template<class Structure, class Operation>
double measure(int n, Operation op) {
    vector<string> keys;
    for (int i = 0; i < n; ++i) keys.push_back(to_string(i));
    vector<double> samples;
    for (int repeat = 0; repeat < 5; ++repeat) {
        Structure object;
        const auto start = chrono::steady_clock::now();
        for (int i = 0; i < n; ++i) op(object, keys[i], i);
        const auto finish = chrono::steady_clock::now();
        samples.push_back(chrono::duration<double, nano>(finish-start).count()/n);
    }
    sort(samples.begin(),samples.end());
    return samples[samples.size()/2];
}

void result(const string& name, int n, double ns) {
    cout << name << ',' << n << ',' << fixed << setprecision(2) << ns << '\n';
}

int main() {
    cout << "structure,operations,median_ns_per_operation\n";
    for (int n : {1000, 10000, 100000}) {
        result("Array", n, measure<Array>(n, [](Array& a,const string& k,int){a.insertEnd(k);}));
        result("SList", n, measure<SList>(n, [](SList& a,const string& k,int){a.insertTail(k);}));
        result("DList", n, measure<DList>(n, [](DList& a,const string& k,int){a.insertTail(k);}));
        result("Queue", n, measure<Queue>(n, [](Queue& a,const string& k,int){a.insert(k);}));
        result("Stack", n, measure<Stack>(n, [](Stack& a,const string& k,int){a.insert(k);}));
        result("CompleteTree", n, measure<CompleteTree>(n, [](CompleteTree& a,const string&,int i){a.insert(i);}));
        result("HashMapChaining", n, measure<HashMapChaining>(n, [](HashMapChaining& a,const string& k,int){a.put(k,k);}));
        result("HashMapCuckoo", n, measure<HashMapCuckoo>(n, [](HashMapCuckoo& a,const string& k,int){a.put(k,k);}));
        result("HashTableDynamic", n, measure<HashTableDynamic>(n, [](HashTableDynamic& a,const string& k,int){a.add(k);}));
    }
}
