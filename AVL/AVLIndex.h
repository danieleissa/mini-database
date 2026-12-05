#ifndef AVLINDEX_H
#define AVLINDEX_H

#include "../Index.h"
#include "AVLTree.h"
#include <string>
#include <vector>

using namespace std;

// adapter class that wraps AVLTree to conform to the databases index adt
// just delegates all the tasks to the avl tree class while keeping them independent from the actual AVLTree implementation

class AVLIndex : public Index {
    private:
        AVLTree tree;
    
    public:
        AVLIndex(bool numericField = false);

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