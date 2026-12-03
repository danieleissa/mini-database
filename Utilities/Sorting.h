#ifndef SORTING_H
#define SORTING_H

#include <string>
#include <utility>
#include <vector>

// custom merge sort utility used as fallback when sorting or retrieving top-k records on a field with no avl index

using namespace std;

class Sorting {
    private:
        static bool comesBefore(const pair<int, string>& a, const pair<int, string>& b, bool ascending, bool isNumeric);
        static void merge(vector<pair<int, string>>& items, int left, int mid, int right, bool ascending, bool isNumeric);
        static void mergeSortHelper(vector<pair<int,string>>& items, int left, int right, bool ascending, bool isNumeric);

    public:
        static vector<int> sortRows(vector<pair<int,string>> items, bool ascending, bool isNumeric);
};

#endif