/* 

AVLIndex.cpp
- implements the self balancing AVL Tree index (f5)
- keeps height balanced after every inerst/delete using the 4 rotation cases
- handles duplicate field values by storing a vector of row indices per key node
- supports numeric or text comparison so numeric ranges/sorts dnot break on string order
- provides exact match, rnage search, ascending/descending sort, min/max, top-k, and tree display

*/


#include "AVLIndex.h"
#include <iostream>
#include <algorithm>
#include <cstdlib>

using namespace std;

AVLIndex::AVLIndex(bool numericField)
    : root(nullptr), nodeCount(0), totalRows(0), isNumeric(numericField) {}

AVLIndex::~AVLIndex() {
    clear();
}

int AVLIndex::compareKeys(const string& a, const string& b) const {

}