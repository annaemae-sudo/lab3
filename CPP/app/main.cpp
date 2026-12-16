#include "structures/array.h"
#include "structures/slist.h"
#include "structures/dlist.h"
#include "structures/stack.h"
#include "structures/queue.h"
#include "structures/tree.h"
#include "structures/hash_table.h"
#include "structures/hashtable_dynamic.h"
#include "storage/serialization.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <unordered_map>
#include <memory>

// Интерактивная оболочка: экземпляры создаются по имени, как в ЛР1.
int main() {
    std::unordered_map<string, std::unique_ptr<IStructure>> objects;
    cout << "LR3: CREATE <type> <name> (M/F/L/S/Q/T/H/C/D), PRINT <name>,\n"
         << "SAVE <name> <file>, LOAD <name> <file>, EXIT. Other commands are from LR1/2.\n";
    string line;
    while (getline(cin, line)) {
        istringstream input(line);
        vector<string> tokens;
        string word;
        while (input >> std::quoted(word)) tokens.push_back(word);
        if (tokens.empty()) continue;
        const string& cmd = tokens[0];
        if (cmd == "EXIT") break;
        try {
            if (cmd == "CREATE") {
                if (tokens.size() != 3) throw runtime_error("CREATE <type> <name>");
                std::unique_ptr<IStructure> object;
                const string& type = tokens[1];
                if (type == "M") object = make_unique<Array>();
                else if (type == "F") object = make_unique<SList>();
                else if (type == "L") object = make_unique<DList>();
                else if (type == "S") object = make_unique<Stack>();
                else if (type == "Q") object = make_unique<Queue>();
                else if (type == "T") object = make_unique<CompleteTree>();
                else if (type == "H") object = make_unique<HashMapChaining>();
                else if (type == "C") object = make_unique<HashMapCuckoo>();
                else if (type == "D") object = make_unique<HashTableDynamic>();
                else throw runtime_error("Unknown structure type");
                if (objects.count(tokens[2])) throw runtime_error("Name already exists");
                objects.emplace(tokens[2], std::move(object));
                cout << "OK\n";
                continue;
            }
            if (tokens.size() < 2 || !objects.count(tokens[1]))
                throw runtime_error("Unknown object name");
            IStructure& object = *objects.at(tokens[1]);
            if (cmd == "PRINT") object.print();
            else if (cmd == "SAVE" || cmd == "LOAD") {
                if (tokens.size() != 3) throw runtime_error("File path required");
                if (cmd == "SAVE") {
                    ofstream out(tokens[2], ios::binary);
                    if (!out) throw runtime_error("Cannot open file");
                    saveBinary(object, out);
                    out.close();
                    if (!out) throw runtime_error("Write failed");
                } else {
                    ifstream in(tokens[2], ios::binary);
                    if (!in) throw runtime_error("Cannot open file");
                    loadBinary(object, in);
                }
                cout << "OK\n";
            } else object.execute(cmd, tokens);
        } catch (const std::exception& e) {
            cout << "ERROR: " << e.what() << endl;
        }
    }
}
