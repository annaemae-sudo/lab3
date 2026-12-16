#ifndef SLIST_H
#define SLIST_H

#include "node.h"
#include "istructure.h"
#include <iostream>
#include <vector>
using namespace std;

class SList : public IStructure {
private:
    Node* head;
    Node* tail;

public:
    SList();
    ~SList();

    void insertHead(string val);
    void insertTail(string val);
    void insertAfter(string target, string val);
    void insertBefore(string target, string val);
    void remove(string val);

    string get(int idx) const;
    bool contains(const string& val) const;
    void print() override;
    void execute(const string& cmd, const vector<string>& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
    void removeAfter(string target);
    void removeBefore(string target);

    vector<string> getAllKeys() const;
};

#endif
