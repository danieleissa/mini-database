#include "IndexManager.h"
#include "AVL/AVLindex.h"

IndexManager::IndexManager()
{
}

IndexManager::~IndexManager()
{
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        delete indexes[i].index;
    }
}

int IndexManager::findEntry(const std::string &field) const
{
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i].field == field)
        {
            return i;
        }
    }
    return -1;
}

bool IndexManager::createIndex(const std::string &field, const std::string &kind, bool numeric)
{
    if (findEntry(field) != -1)
    {
        return false;
    }
    Index *newIndex = nullptr;
    if (kind == "hash")
    {
        newIndex = new HashIndex();
    }
    if (kind == "avl")
    {
        newIndex = new AVLIndex(numeric);
    }
    if (newIndex == nullptr)
    {
        return false;
    }
    IndexEntry entry;
    entry.field = field;
    entry.index = newIndex;
    indexes.push_back(entry);
    return true;
}

bool IndexManager::removeIndex(const std::string &field)
{
    int pos = findEntry(field);
    if (pos == -1)
    {
        return false;
    }
    delete indexes[pos].index;
    indexes.erase(indexes.begin() + pos);
    return true;
}

bool IndexManager::hasIndex(const std::string &field) const
{
    return findEntry(field) != -1;
}

Index *IndexManager::getIndex(const std::string &field) const
{
    int pos = findEntry(field);
    if (pos == -1)
    {
        return nullptr;
    }
    return indexes[pos].index;
}

int IndexManager::getIndexCount() const
{
    return (int)indexes.size();
}

std::string IndexManager::getFieldAt(int i) const
{
    if (i < 0 || i >= (int)indexes.size())
    {
        return "";
    }
    return indexes[i].field;
}

void IndexManager::addValue(const std::string &field, const std::string &key, int row)
{
    int pos = findEntry(field);
    if (pos == -1)
    {
        return;
    }
    indexes[pos].index->insert(key, row);
}

void IndexManager::removeValue(const std::string &field, const std::string &key, int row)
{
    int pos = findEntry(field);
    if (pos == -1)
    {
        return;
    }
    indexes[pos].index->remove(key, row);
}

void IndexManager::updateValue(const std::string &field, const std::string &oldKey, const std::string &newKey, int row)
{
    int pos = findEntry(field);
    if (pos == -1)
    {
        return;
    }
    indexes[pos].index->remove(oldKey, row);
    indexes[pos].index->insert(newKey, row);
}

void IndexManager::clearAll()
{
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        indexes[i].index->clear();
    }
}
