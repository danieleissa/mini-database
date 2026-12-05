/*
custom merge sort implementation for unindexed SORT and TOP K queries
*/
#include "Sorting.h"
#include <cstdlib>

using namespace std;

bool Sorting::comesBefore(const pair<int, string>& a, const pair<int, string>& b, bool ascending, bool isNumeric) {
    int cmp = 0;
    if (isNumeric) {
        char* endA = nullptr;
        char* endB = nullptr;  
        double valA = strtod(a.second.c_str(), &endA);
        double valB = strtod(b.second.c_str(), &endB);

        if (endA != a.second.c_str() && *endA == '\0' && endB != b.second.c_str() && *endB == '\0') {
            if (valA < valB)
                cmp = -1;
            else if (valA > valB)
                cmp = 1;
        }
    } else {
        if (a.second < b.second)
            cmp = -1;
        else if (a.second > b.second)
            cmp = 1;
    }

    if (cmp == 0) {
        return a.first < b.first;
    }
    return ascending ? (cmp < 0) : (cmp > 0);
}

void Sorting::merge(vector<pair<int,string>>& items, int left, int mid, int right, bool ascending, bool isNumeric) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    vector<pair<int, string>> L(n1);
    vector<pair<int, string>> R(n2);

    for (int i = 0; i < n1; i++)
        L[i] = items[left + i];
    for (int j = 0; j < n2; j++)
        R[j] = items[mid + 1 + j];
    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (comesBefore(L[i], R[j], ascending, isNumeric))
            items[k++] = L[i++];
        else
            items[k++] = R[j++];
    }
    while (i < n1)
        items[k++] = L[i++];
    while (j < n2)
        items[k++] = R[j++];
}

void Sorting::mergeSortHelper(vector<pair<int, string>> &items, int left, int right, bool ascending, bool isNumeric) {
    if (left >= right)
        return;

    int mid = left + (right - left) / 2;
    mergeSortHelper(items, left, mid, ascending, isNumeric);
    mergeSortHelper(items, mid + 1, right, ascending, isNumeric);
    merge(items, left, mid, right, ascending, isNumeric);
}

vector<int> Sorting::sortRows(vector<pair<int, string>> items, bool ascending, bool isNumeric) {
    if (!items.empty()) {
        mergeSortHelper(items, 0, (int)items.size() - 1, ascending, isNumeric);
    }
    vector<int> orderedRows;
    orderedRows.reserve(items.size());
    for (int i = 0; i < (int)items.size(); i++) {
        orderedRows.push_back(items[i].first);
    }
    return orderedRows;
}