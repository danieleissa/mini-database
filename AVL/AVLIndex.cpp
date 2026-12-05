/* 
implements the index ADT by delegating all operations to the actual AVLTree
keeps the database query engine independent of tree implementation details...
*/

#include "AVLIndex.h"

using namespace std;

AVLIndex::AVLIndex(bool numericField) : tree(numericField) {}

void AVLIndex::insert(const string &key, int row) {
    tree.insert(key, row);
}

void AVLIndex::remove(const string &key, int row) {
    tree.remove(key, row);
}

void AVLIndex::clear() {
    tree.clear();
}

vector<int> AVLIndex::findExact(const string &key) const {
    return tree.findExact(key);
}

vector<int> AVLIndex::findRange(const string &low, const string &high) const {
    return tree.findRange(low, high);
}

vector<int> AVLIndex::getSorted(bool ascending) const {
    return tree.getSorted(ascending);
}

vector<int> AVLIndex::getTopK(int k, bool highest) const {
    return tree.getTopK(k, highest);
}

bool AVLIndex::supportsRange() const {
    return true;
}

bool AVLIndex::supportsOrder() const {
    return true;
}

string AVLIndex::getTypeName() const {
    return "AVL";
}

int AVLIndex::getSize() const {
    return tree.getTotalRows();
}

vector<int> AVLIndex::getMin() const {
    return tree.getMin();
}

vector<int> AVLIndex::getMax() const {
    return tree.getMax();
}

int AVLIndex::getHeight() const {
    return tree.getHeight();
}

int AVLIndex::getNodeCount() const {
    return tree.getNodeCount();
}

void AVLIndex::printTree() const {
    tree.printTree();
}