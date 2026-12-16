#include "slist.h"
#include "storage/binary_io.h"
#include <utility>

SList::SList() : head(nullptr), tail(nullptr) {}

SList::~SList() {
    while (head != nullptr) {
        Node* temp = head;
        head = head->next;
        delete temp;
    }
}

void SList::insertHead(string val) {
    Node* newNode = new Node(val, head);
    head = newNode;
    if (tail == nullptr) {
        tail = newNode;
    }
}

void SList::insertTail(string val) {
    Node* newNode = new Node(val);
    if (tail != nullptr) {
        tail->next = newNode;
    } else {
        head = newNode;
    }
    tail = newNode;
}

void SList::insertAfter(string target, string val) {
    Node* current = head;
    while (current != nullptr && current->data != target) {
        current = current->next;
    }
    if (current != nullptr) {
        Node* newNode = new Node(val, current->next);
        current->next = newNode;
        if (current == tail) {
            tail = newNode;
        }
    }
}

void SList::insertBefore(string target, string val) {
    if (head == nullptr) return;

    if (head->data == target) {
        insertHead(val);
        return;
    }

    Node* current = head;
    while (current->next != nullptr && current->next->data != target) {
        current = current->next;
    }
    if (current->next != nullptr) {
        Node* newNode = new Node(val, current->next);
        current->next = newNode;
    }
}

void SList::remove(string val) {
    if (head == nullptr) return;

    if (head->data == val) {
        Node* temp = head;
        head = head->next;
        if (head == nullptr) {
            tail = nullptr;
        }
        delete temp;
        return;
    }

    Node* current = head;
    while (current->next != nullptr && current->next->data != val) {
        current = current->next;
    }

    if (current->next != nullptr) {
        Node* temp = current->next;
        current->next = temp->next;
        if (temp == tail) {
            tail = current;
        }
        delete temp;
    }
}

void SList::print() {
    Node* current = head;
    cout << "SList: ";
    while (current != nullptr) {
        cout << current->data << " -> ";
        current = current->next;
    }
    cout << "nullptr" << endl;
}

void SList::removeAfter(string target) {
    if (head == nullptr) return;

    Node* current = head;
    while (current != nullptr && current->data != target) {
        current = current->next;
    }

    if (current != nullptr && current->next != nullptr) {
        Node* temp = current->next;
        current->next = temp->next;

        if (temp == tail) {
            tail = current;
        }
        delete temp;
    }
}

void SList::removeBefore(string target) {
    if (head == nullptr || head->next == nullptr) return;

    if (head->next->data == target) {
        Node* temp = head;
        head = head->next;
        delete temp;
        return;
    }

    Node* current = head;
    while (current->next != nullptr && current->next->next != nullptr) {
        if (current->next->next->data == target) {
            Node* temp = current->next;
            current->next = temp->next;
            delete temp;
            return;
        }
        current = current->next;
    }
}

void SList::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "FPUSH") {
        if (tokens.size() < 4) { cout << "FPUSH: missing args" << endl; return; }
        string mode = tokens[2];
        string val = tokens[3];
        if (mode == "HEAD") insertHead(val);
        else if (mode == "TAIL") insertTail(val);
        else if (mode == "AFTER" && tokens.size() >= 5) insertAfter(val, tokens[4]);
        else if (mode == "BEFORE" && tokens.size() >= 5) insertBefore(val, tokens[4]);
    }
    else if (cmd == "FDEL") {
        if (tokens.size() < 3) { cout << "FDEL: missing value" << endl; return; }

        if (tokens.size() >= 4) {
            string mode = tokens[2];
            string target = tokens[3];

            if (mode == "AFTER") {
                removeAfter(target);
            } else if (mode == "BEFORE") {
                removeBefore(target);
            } else {
                remove(tokens[2]);
            }
        } else {
            remove(tokens[2]);
        }
    }
    else if (cmd == "FGET") {
        if (tokens.size() < 3) { cout << "FGET: missing index" << endl; return; }
        cout << get(stoi(tokens[2])) << endl;
    }
}
char SList::getType() const { return 'F'; }

void SList::save(ostream& out) const {
    size_t count = 0;
    for (const Node* cur = head; cur; cur = cur->next) ++count;
    binary::writeCount(out, count);
    for (const Node* cur = head; cur; cur = cur->next)
        binary::writeString(out, cur->data);
}

void SList::load(istream& in) {
    SList tmp;
    const auto count = binary::readCount(in);
    for (unsigned i = 0; i < count; ++i) tmp.insertTail(binary::readString(in));
    swap(head, tmp.head); swap(tail, tmp.tail);
}

vector<string> SList::getAllKeys() const {
    vector<string> result;
    Node* current = head;
    while (current != nullptr) {
        result.push_back(current->data);
        current = current->next;
    }
    return result;
}
// Чтение по индексу и поиск значения.
string SList::get(int idx) const {
    if (idx < 0) return "ERROR";
    const Node* cur = head;
    while (cur && idx > 0) { cur = cur->next; --idx; }
    return cur ? cur->data : "ERROR";
}

bool SList::contains(const string& val) const {
    for (const Node* cur = head; cur; cur = cur->next)
        if (cur->data == val) return true;
    return false;
}
