#include "stack.h"
#include "storage/binary_io.h"
#include <utility>

Stack::Stack() : head(nullptr) {}

Stack::~Stack() {
    while (head != nullptr) {
        Node* temp = head;
        head = head->next;
        delete temp;
    }
}

void Stack::insert(string val) {
    Node* newNode = new Node(val, head);
    head = newNode;
}

string Stack::remove() {
    if (head == nullptr) {
        return "EMPTY";
    }
    Node* temp = head;
    string val = temp->data;
    head = head->next;
    delete temp;
    return val;
}

void Stack::print() {
    Node* current = head;
    cout << "Stack (top -> bottom): ";
    while (current != nullptr) {
        cout << current->data << " ";
        current = current->next;
    }
    cout << endl;
}

void Stack::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "SPUSH") {
        if (tokens.size() < 3) { cout << "SPUSH: missing value" << endl; return; }
        insert(tokens[2]);
    } else if (cmd == "SPOP") {
        cout << remove() << endl;
    }
}

void Stack::save(ostream& out) const {
    size_t count = 0;
    for (const Node* cur = head; cur; cur = cur->next) ++count;
    binary::writeCount(out, count);
    for (const Node* cur = head; cur; cur = cur->next)
        binary::writeString(out, cur->data);
}

void Stack::load(istream& in) {
    Stack tmp;
    const auto count = binary::readCount(in);
    vector<string> values;
    for (unsigned i = 0; i < count; ++i) values.push_back(binary::readString(in));
    for (auto it = values.rbegin(); it != values.rend(); ++it) tmp.insert(*it);
    swap(head, tmp.head);
}

char Stack::getType() const {
    return 'S';
}
