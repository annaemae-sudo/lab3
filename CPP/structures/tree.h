#ifndef TREE_H
#define TREE_H

#include "istructure.h"
#include <iostream>
#include <string>
#include <vector>
using namespace std;

struct TNode {
    int data;
    TNode* left;
    TNode* right;
    TNode(int val) : data(val), left(nullptr), right(nullptr) {}
};

class CompleteTree : public IStructure {
private:
    TNode* root;
    int nodeCount;
    void destroyTree(TNode* node);
    bool isCompleteRec(const TNode* node, size_t index, size_t totalNodes) const;

public:
    CompleteTree();
    ~CompleteTree();

    void insert(int val);
    bool search(int val) const;
    bool isComplete() const;
    vector<int> values() const;
    int length() const { return nodeCount; }
    void check();

    void print() override;
    void printSnake(); // <--- ДОБАВЛЕНО: обход змейкой
    void execute(const string& cmd, const vector<string>& tokens) override;
    void save(ostream& out) const override;
    void load(istream& in) override;
    char getType() const override;
};

#endif
