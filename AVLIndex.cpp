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
    