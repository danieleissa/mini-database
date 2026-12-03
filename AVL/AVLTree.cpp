/*

*/

#include "AVLTree.h"
#include <algorithm>
#include <cstdlib>

using namespace std;

AVLTree::AVLTree(bool numericField)
    : root(nullptr), nodeCount(0), totalRows(0), isNumeric(numericField) {}

AVLTree::~AVLTree() {
    clear();
}

int AVLTree::compareKeys(const string& a, const string& b) const {
    if (isNumeric) {
        char* endA = nullptr;
        char* endB = nullptr;
        double valA = strtod(a.c_str(), &endA);
        double valB = strtod(b.c_str(), &endB);

        if (endA != a.c_str() && *endA == '\0' && endB != b.c_str() && *endB == '\0') {
            if (valA < valB)
                return -1;
            if (valA > valB)
                return 1;
            return 0;
        }
    }
    if (a < b) 
        return -1;
    if (a > b)
        return 1;
    return 0;
}

int AVLTree::nodeHeight(AVLNode* n) const {
    return (n == nullptr) ? 0 : n->height;
}

int AVLTree::getBalance(AVLNode* n) const {
    if (n == nullptr)
        return 0;
    return nodeHeight(n->left) - nodeHeight(n->right);
}

void AVLTree::updateHeight(AVLNode* n) {
    if (n != nullptr) {
        n->height = 1 + max(nodeHeight(n->left), nodeHeight(n->right));
    }
}

AVLNode* AVLTree::rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;
    x->right = y;
    y->left = T2;

    updateHeight(y);
    updateHeight(x);
    return x;
}

AVLNode* AVLTree::rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    updateHeight(x);
    updateHeight(y);
    return y;
}

AVLNode* AVLTree::insertNode(AVLNode* node, const string& key, int row) {
    if (node == nullptr) {
        nodeCount++;
        totalRows++;
        return new AVLNode(key, row);
    }

    int cmp = compareKeys(key, node->key);
    if (cmp < 0) {
        node->left = insertNode(node->left, key, row);
    } else if (cmp > 0) {
        node->right = insertNode(node->right, key, row);
    } else {
        for (int i = 0; i < (int)node->rows.size(); i++) {
            if (node->rows[i] == row)
                return node;
        }
        node->rows.push_back(row);
        totalRows++;
        return node;
    }
    updateHeight(node);
    int balance = getBalance(node);

    // LL
    if (balance > 1 && compareKeys(key, node->left->key) < 0) 
        return rotateRight(node);
    // RR
    if (balance < -1 && compareKeys(key, node->right->key) > 0)
        return rotateLeft(node);
    // LR
    if (balance > 1 && compareKeys(key, node->left->key) > 0) {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    // RL
    if (balance < -1 && compareKeys(key, node->right->key) < 0) {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }
}

void AVLTree::destroyTree(AVLNode* node) {
    if (node == nullptr)
        return;
    destroyTree(node->left);
    destroyTree(node->right);
    delete node;
}

void AVLTree::insert(const string& key, int row) {
    root = insertNode(root, key, row);
}

void AVLTree::clear() {
    destroyTree(root);
    root = nullptr;
    nodeCount = 0;
    totalRows = 0;
}

int AVLTree::getHeight() const {
    return nodeHeight(root);
}

int AVLTree::getNodeCount() const {
    return nodeCount;
}

int AVLTree::getTotalRows() const {
    return totalRows;
}