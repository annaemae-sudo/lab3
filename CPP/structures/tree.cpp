#include "tree.h"
#include <vector>
#include <queue>
#include <utility>
#include "storage/binary_io.h"

void CompleteTree::destroyTree(TNode* node) {
    if (node == nullptr) return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

CompleteTree::CompleteTree() : root(nullptr), nodeCount(0) {}

CompleteTree::~CompleteTree() {
    destroyTree(root);
}

char CompleteTree::getType() const { return 'T'; }

//вставка по узлам
void CompleteTree::insert(int val) {
    TNode* newNode = new TNode(val);

    if (root == nullptr) {
        root = newNode;
        nodeCount++;
        return;
    }

    nodeCount++;
    int target = nodeCount;
    int bits[32];
    int bitCount = 0;
    while (target > 1) {
        bits[bitCount++] = target % 2;
        target /= 2;
    }

    TNode* current = root;
    for (int i = bitCount - 1; i >= 0; --i) {
        if (i == 0) {
            if (bits[i] == 0) current->left = newNode;
            else current->right = newNode;
        } else {
            if (bits[i] == 0) current = current->left;
            else current = current->right;
        }
    }
}

//поиск
static bool searchRec(TNode* node, int val) {
    if (node == nullptr) return false;
    if (node->data == val) return true;
    return searchRec(node->left, val) || searchRec(node->right, val);
}

bool CompleteTree::search(int val) const {
    return searchRec(root, val);
}

//проверко
bool CompleteTree::isCompleteRec(const TNode* node, size_t index, size_t totalNodes) const {
    if (node == nullptr) return true;
    if (index >= totalNodes) return false;

    return isCompleteRec(node->left, 2 * index + 1, totalNodes) &&
           isCompleteRec(node->right, 2 * index + 2, totalNodes);
}

void CompleteTree::check() {
    cout << (isComplete() ? "TRUE" : "FALSE") << endl;
}

//выводим
void CompleteTree::print() {
    cout << "Tree (levels): ";
    for (int val : values()) cout << val << " ";
    cout << endl;
}

// вывод змейкой
void CompleteTree::printSnake() {
    if (!root) { cout << endl; return; }
    queue<const TNode*> q;
    q.push(root);
    bool leftToRight = true;
    while (!q.empty()) {
        vector<int> level;
        const size_t count = q.size();
        for (size_t i = 0; i < count; ++i) {
            const TNode* cur = q.front();
            q.pop();
            level.push_back(cur->data);
            if (cur->left) q.push(cur->left);
            if (cur->right) q.push(cur->right);
        }
        for (size_t i = 0; i < level.size(); ++i) {
            const size_t idx = leftToRight ? i : level.size() - 1 - i;
            cout << level[idx];
            if (i + 1 < level.size()) cout << " - ";
        }
        cout << endl;
        leftToRight = !leftToRight;
    }
}

//сохранялко
void CompleteTree::save(ostream& out) const {
    binary::writeCount(out, nodeCount);
    for (int val : values()) binary::writeInt(out, val);
}

//загрузко
void CompleteTree::load(istream& in) {
    CompleteTree tmp;
    const auto count = binary::readCount(in);
    for (unsigned i = 0; i < count; ++i) tmp.insert(binary::readInt(in));
    swap(root, tmp.root);
    swap(nodeCount, tmp.nodeCount);
}

//команди
void CompleteTree::execute(const string& cmd, const vector<string>& tokens) {
    if (cmd == "TINSERT") {
        if (tokens.size() < 3) { cout << "TINSERT: missing value" << endl; return; }
        const int val = stoi(tokens[2]);
        insert(val);
        cout << "Inserted " << val << endl;
    } else if (cmd == "TGET") {
        if (tokens.size() < 3) { cout << "TGET: missing value" << endl; return; }
        cout << (search(stoi(tokens[2])) ? "TRUE" : "FALSE") << endl;
    } else if (cmd == "TCHECK") {
        check();
    } else if (cmd == "TSNAKE") {
        printSnake();
    }
}
bool CompleteTree::isComplete() const {
    return isCompleteRec(root, 0, static_cast<size_t>(nodeCount));
}

vector<int> CompleteTree::values() const {
    vector<int> result;
    queue<const TNode*> q;
    if (root) q.push(root);
    while (!q.empty()) {
        const TNode* cur = q.front();
        q.pop();
        result.push_back(cur->data);
        if (cur->left) q.push(cur->left);
        if (cur->right) q.push(cur->right);
    }
    return result;
}
