#ifndef INDEXMANAGER_H
#define INDEXMANAGER_H

#include <string>
#include <vector>
#include "Index.h"
#include "HashIndex.h"
#include "AVL/AVLIndex.h"


struct IndexEntry
{
    std::string field;
    Index *index;
};

class IndexManager
{
public:
    IndexManager();
    ~IndexManager();

    bool createIndex(const std::string &field, const std::string &kind, bool numeric = false);
    bool removeIndex(const std::string &field);
    bool hasIndex(const std::string &field) const;
    Index *getIndex(const std::string &field) const;
    int getIndexCount() const;
    std::string getFieldAt(int i) const;

    void addValue(const std::string &field, const std::string &key, int row);
    void removeValue(const std::string &field, const std::string &key, int row);
    void updateValue(const std::string &field, const std::string &oldKey, const std::string &newKey, int row);
    void clearAll();

private:
    std::vector<IndexEntry> indexes;
    int findEntry(const std::string &field) const;
};

#endif
