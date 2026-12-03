#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>
#include <vector>

using namespace std;

// single node inside an AVL tree
// stores one unique key, a vector of all record row indices that share that key
// and subtree height for balance checks
struct AVLNode {
    string key;
    vector<int> rows;
    int height;
    AVLNode* left;
    AVLNode* right;

    AVLNode(const string& k, int row) 
        : key(k), height(1), left(nullptr), right(nullptr) {
            rows.push_back(row);
        }
};

// selfbalancing BST supporting duped values per key and numeric/lexicographical key ordering
class AVLTree {
    private:
        AVLNode* root;
        int nodeCount;
        int totalRows;
        bool isNumeric;

        int compareKeys(const string& a, const string& b) const;
        int nodeHeight(AVLNode* n) const;
        int getBalance(AVLNode* n) const;
        void updateHeight(AVLNode* n);

        AVLNode* rotateRight(AVLNode* y);
        AVLNode* rotateLeft(AVLNode* x);

        AVLNode* insertNode(AVLNode* node, const string& key, int row);
        void destroyTree(AVLNode* node);

    public:
        AVLTree(bool numericField = false);
        ~AVLTree();

        void insert(const string& key, int row);
        void clear();

        int getHeight() const;
        int getNodeCount() const;
        int getTotalRows() const;
};

#endif