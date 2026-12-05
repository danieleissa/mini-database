/*

*/

#include "AVLTree.h"
#include <cstdlib>
#include <iostream>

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
        int lh = nodeHeight(n->left);
        int rh = nodeHeight(n->right);
        n->height = 1 + (lh > rh ? lh : rh);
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

    return node;
}

AVLNode* AVLTree::removeNode(AVLNode* node, const string& key, int row) {
    if (node == nullptr)
        return nullptr;
    
    int cmp = compareKeys(key, node->key);
    if (cmp < 0) {
        node->left = removeNode(node->left, key, row);
    } else if (cmp > 0) {
        node->right = removeNode(node->right, key, row);
    } else {
        for (int i = 0; i < (int)node->rows.size(); i++) {
            if (node->rows[i] == row) {
                node->rows.erase(node->rows.begin() + i);
                totalRows--;
                break;
            }
        }

        if (!node->rows.empty()) {
            return node;
        }

        if (node->left == nullptr || node->right == nullptr) {
            AVLNode* temp = (node->left != nullptr) ? node->left : node->right;
            delete node;
            nodeCount--;
            return temp;
        } else {
            AVLNode* successor = minValueNode(node->right);
            node->key = successor->key;
            node->rows = successor->rows;

            successor->rows.clear();
            node->right = removeNode(node->right, successor->key, -1);
        }
    }

    if (node == nullptr)
        return nullptr;

    updateHeight(node);
    int balance = getBalance(node);

    // LL
    if (balance > 1 && getBalance(node->left) >= 0)
        return rotateRight(node);
    //LR
    if (balance > 1 && getBalance(node->left) < 0)
    {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    // RR
    if (balance < -1 && getBalance(node->right) <= 0)
        return rotateLeft(node);

    // RL
    if (balance < -1 && getBalance(node->right) > 0)
    {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}

AVLNode* AVLTree::minValueNode(AVLNode* node) const {
    AVLNode* curr = node;
    while (curr != nullptr && curr->left != nullptr) {
        curr = curr->left;
    }
    return curr;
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

void AVLTree::remove(const string& key, int row) {
    root = removeNode(root, key, row);
}

vector<int> AVLTree::findExact(const string& key) const {
    AVLNode* curr = root;
    while(curr != nullptr) {
        int cmp = compareKeys(key, curr->key);
        if (cmp == 0)
            return curr->rows;
        else if (cmp < 0)
            curr = curr->left;
        else
            curr = curr->right;
    }
    return {};
}

void AVLTree::rangeHelper(AVLNode* node, const string& low, const string& high, vector<int>& result) const {
    if (node == nullptr)
        return;
    
    int cmpLow = compareKeys(node->key, low);
    int cmpHigh = compareKeys(node->key, high);

    if (cmpLow > 0) {
        rangeHelper(node->left, low, high, result);
    }

    if (cmpLow >= 0 && cmpHigh <= 0) {
        for (int i = 0; i < (int)node->rows.size(); i++) {
            result.push_back(node->rows[i]);
        }
    }

    if (cmpHigh < 0) {
        rangeHelper(node->right, low, high, result);
    }
}

vector<int> AVLTree::findRange(const string& low, const string& high) const {
    vector<int> result;
    if (compareKeys(low, high) > 0) {
        return result;
    }
    rangeHelper(root, low, high, result);
    return result;
}

void AVLTree::inOrderHelper(AVLNode* node, bool ascending, vector<int>& result) const {
    if (node == nullptr)
        return;
    
    if (ascending) {
        inOrderHelper(node->left, true, result);
        for (int i = 0; i < (int)node->rows.size(); i++)
            result.push_back(node->rows[i]);
        inOrderHelper(node->right, true, result);
    } else {
        inOrderHelper(node->right, false, result);
        for (int i = 0; i < (int)node->rows.size(); i++)
            result.push_back(node->rows[i]);
        inOrderHelper(node->left, false, result);
    }
}

void AVLTree::topKHelper(AVLNode* node, int k, bool highest, vector<int>& result) const
{
    if (node == nullptr || (int)result.size() >= k)
        return;

    if (highest) {
        topKHelper(node->right, k, true, result);
        for (int i = 0; i < (int)node->rows.size() && (int)result.size() < k; i++)
            result.push_back(node->rows[i]);
        topKHelper(node->left, k, true, result);
    } else {
        topKHelper(node->left, k, false, result);
        for (int i = 0; i < (int)node->rows.size() && (int)result.size() < k; i++)
            result.push_back(node->rows[i]);
        topKHelper(node->right, k, false, result);
    }
}

vector<int> AVLTree::getTopK(int k, bool highest) const {
    vector<int> result;
    if (k <= 0)
        return result;
    topKHelper(root, k, highest, result);
    return result;
}

vector<int> AVLTree::getSorted(bool ascending) const {
    vector<int> result;
    inOrderHelper(root, ascending, result);
    return result;
}

vector<int> AVLTree::getMin() const {
    if (root == nullptr)
        return {};
    AVLNode* curr = root;
    while (curr->left != nullptr)
        curr = curr->left;
    return curr->rows;
}

vector<int> AVLTree::getMax() const {
    if (root == nullptr)
        return {};
    AVLNode* curr = root;
    while (curr->right != nullptr)
        curr = curr->right;
    return curr->rows;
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


void AVLTree::printTreeHelper(AVLNode* node, const string& prefix, bool isLeft) const {
    if (node == nullptr)
        return;

    cout << prefix << (isLeft ? "|-- " : "\\-- ")
         << node->key << " (rows: " << node->rows.size() << ", h: " << node->height << ")\n";

    string nextPrefix = prefix + (isLeft ? "|   " : "    ");
    if (node->left != nullptr || node->right != nullptr)
    {
        if (node->left != nullptr)
            printTreeHelper(node->left, nextPrefix, true);
        else
            cout << nextPrefix << "|-- [null]\n";

        if (node->right != nullptr)
            printTreeHelper(node->right, nextPrefix, false);
        else
            cout << nextPrefix << "\\-- [null]\n";
    }
}

void AVLTree::printTree() const {
    cout << "AVL Tree Stats -> Height: " << getHeight()
         << ", Distinct Keys (Nodes): " << nodeCount
         << ", Total Indexed Records: " << totalRows << "\n";

    if (root == nullptr) {
        cout << "(Tree is empty)\n";
        return;
    }

    if (nodeCount > 31) {
        cout << "(Tree has " << nodeCount << " nodes — too large to display visually on screen)\n";
        return;
    }

    cout << root->key << " (rows: " << root->rows.size() << ", h: " << root->height << ")\n";
    if (root->left != nullptr || root->right != nullptr) {
        if (root->left != nullptr)
            printTreeHelper(root->left, "", true);
        else
            cout << "|-- [null]\n";

        if (root->right != nullptr)
            printTreeHelper(root->right, "", false);
        else
            cout << "\\-- [null]\n";
    }
}