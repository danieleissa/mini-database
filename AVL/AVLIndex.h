#ifndef AVLINDEX_H
#define AVLINDEX_H

#include "Index.h"
#include <string>
#include <vector>

using namespace std;

// AVL Tree node
// + subtree height 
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

class AVLIndex : public Index {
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
        AVLNode* removeNode(AVLNode* node, const string& key, int row);
        AVLNode* minValueNode(AVLNode* node) const;
        void destroyTree(AVLNode *node);     

        void rangeHelper(AVLNode* node, const string& low, const string&  high, vector<int>& result) const;
        void inOrderHelper(AVLNode* node, bool ascending, vector<int>& result) const;
        void TopKHelper(AVLNode* node, const string& prefix, bool isLeft) const;
        void printTreeHelper(AVLNode* node, const string& prefix, bool isLeft) const;

    public:
        AVLIndex(bool numericfield = false);
        ~AVLIndex() override;
        
        void insert(const string& key, int row) override;
        void remove(const string& key, int row) override;
        void clear() override;

        vector<int> findExact(const string& key) const override;
        vector<int> findRange(const string& low, const string& high) const override;
        vector<int> getSorted(bool ascending) const override;
        vector<int> getTopK(int k, bool highest) const override;

        bool supportsRange() const override;
        bool supportsOrder() const override;
        string getTypeName() const override;
        int getSize() const override;

        vector<int> getMin() const;
        vector<int> getMax() const;
        int getHeight() const;
        int getNodeCount() const;
        void printTree() const;
};


#endif