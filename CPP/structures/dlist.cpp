#include "dlist.h"
#include "storage/binary_io.h"
#include <utility>

DNode::DNode(string val, DNode* p, DNode* n) : data(val), prev(p), next(n) {}

DList::DList() : head(nullptr), tail(nullptr) {}

DList::~DList() {
    while (head != nullptr) {
        DNode* temp = head;
        head = head->next;
        delete temp;
    }
}

// вставка наверх
void DList::insertHead(string val) {
    DNode* newNode = new DNode(val, nullptr, head);
    if (head != nullptr) {
        head->prev = newNode;
    } else {
        tail = newNode;
    }
    head = newNode;
}

// вставка в хвост
void DList::insertTail(string val) {
    DNode* newNode = new DNode(val, tail, nullptr);
    if (tail != nullptr) {
        tail->next = newNode;
    } else {
        head = newNode;
    }
    tail = newNode;
}

// вставка после эла
void DList::insertAfter(string target, string val) {
    DNode* current = head;
    while (current != nullptr && current->data != target) {
        current = current->next;
    }
    if (current != nullptr) {
        DNode* newNode = new DNode(val, current, current->next);
        if (current->next != nullptr) {
            current->next->prev = newNode;
        } else {
            tail = newNode;
        }
        current->next = newNode;
    }
}

// вставка перед элом
void DList::insertBefore(string target, string val) {
    DNode* current = head;
    while (current != nullptr && current->data != target) {
        current = current->next;
    }
    if (current != nullptr) {
        DNode* newNode = new DNode(val, current->prev, current);
        if (current->prev != nullptr) {
            current->prev->next = newNode;
        } else {
            head = newNode;
        }
        current->prev = newNode;
    }
}

// удаление по значению
void DList::remove(string val) {
    DNode* current = head;
    while (current != nullptr && current->data != val) {
        current = current->next;
    }
    if (current != nullptr) {
        if (current->prev != nullptr) {
            current->prev->next = current->next;
        } else {
            head = current->next;
        }
        if (current->next != nullptr) {
            current->next->prev = current->prev;
        } else {
            tail = current->prev;
        }
        delete current;
    }
}

void DList::removeAfter(string target) {
    if (head == nullptr) return;

    DNode* current = head;
    while (current != nullptr && current->data != target) {
        current = current->next;
    }

    if (current != nullptr && current->next != nullptr) {
        DNode* temp = current->next;
        current->next = temp->next;

        if (temp->next != nullptr) {
            temp->next->prev = current;
        } else {
            tail = current;
        }
        delete temp;
    }
}

void DList::removeBefore(string target) {
    if (head == nullptr) return;

    DNode* current = head;
    while (current != nullptr && current->data != target) {
        current = current->next;
    }

    if (current != nullptr && current->prev != nullptr) {
        DNode* temp = current->prev;
        current->prev = temp->prev;

        if (temp->prev != nullptr) {
            temp->prev->next = current;
        } else {
            head = current;
        }
        delete temp;
    }
}

void DList::print() {
    DNode* current = head;
    cout << "DList: ";
    while (current != nullptr) {
        cout << current->data << " <-> ";
        current = current->next;
    }
    cout << "nullptr" << endl;
}

void DList::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "LPUSH") {
        if (tokens.size() < 4) { cout << "LPUSH: missing args" << endl; return; }
        string mode = tokens[2];
        string val = tokens[3];
        if (mode == "HEAD") insertHead(val);
        else if (mode == "TAIL") insertTail(val);
        else if (mode == "AFTER" && tokens.size() >= 5) insertAfter(val, tokens[4]);
        else if (mode == "BEFORE" && tokens.size() >= 5) insertBefore(val, tokens[4]);
    }
    else if (cmd == "LDEL") {
        if (tokens.size() < 3) { cout << "LDEL: missing value" << endl; return; }

        if (tokens.size() >= 4) {
            string mode = tokens[2];
            string val = tokens[3];
            if (mode == "AFTER") removeAfter(val);
            else if (mode == "BEFORE") removeBefore(val);
            else remove(tokens[2]);
        } else {
            remove(tokens[2]);
        }
    } else if (cmd == "LGET") {
        if (tokens.size() < 3) { cout << "LGET: missing index" << endl; return; }
        cout << get(stoi(tokens[2])) << endl;
    }
}

char DList::getType() const { return 'L'; }

void DList::save(ostream& out) const {
    size_t count = 0;
    for (const DNode* cur = head; cur; cur = cur->next) ++count;
    binary::writeCount(out, count);
    for (const DNode* cur = head; cur; cur = cur->next)
        binary::writeString(out, cur->data);
}

void DList::load(istream& in) {
    DList tmp;
    const auto count = binary::readCount(in);
    for (unsigned i = 0; i < count; ++i) tmp.insertTail(binary::readString(in));
    swap(head, tmp.head); swap(tail, tmp.tail);
}

string DList::getTail() const {
    if (tail != nullptr) return tail->data;
    return "";
}

void DList::clear() {
    while (head != nullptr) {
        DNode* temp = head;
        head = head->next;
        delete temp;
    }
    tail = nullptr;
}
// Чтение по индексу и поиск значения.
string DList::get(int idx) const {
    if (idx < 0) return "ERROR";
    const DNode* cur = head;
    while (cur && idx > 0) { cur = cur->next; --idx; }
    return cur ? cur->data : "ERROR";
}

bool DList::contains(const string& val) const {
    for (const DNode* cur = head; cur; cur = cur->next)
        if (cur->data == val) return true;
    return false;
}
