#include "HashIndex.h"

const int START_SIZE = 101;

HashIndex::HashIndex()
{
    table.resize(START_SIZE);
    for (int i = 0; i < START_SIZE; i++)
    {
        table[i].state = SLOT_EMPTY;
    }
    numKeys = 0;
    numDeleted = 0;
    numRows = 0;
}

int HashIndex::hashFunction(const std::string &key) const
{
    unsigned int hash = 0;
    for (int i = 0; i < (int)key.size(); i++)
    {
        hash = hash * 31 + (unsigned char)key[i];
    }
    return (int)(hash % table.size());
}

int HashIndex::findSlot(const std::string &key) const
{
    int size = table.size();
    int pos = hashFunction(key);
    for (int i = 0; i < size; i++)
    {
        if (table[pos].state == SLOT_EMPTY)
        {
            return -1;
        }
        if (table[pos].state == SLOT_USED && table[pos].key == key)
        {
            return pos;
        }
        pos = (pos + 1) % size;
    }
    return -1;
}

void HashIndex::grow()
{
    std::vector<Slot> oldTable = table;
    int newSize = oldTable.size() * 2 + 1;
    table.clear();
    table.resize(newSize);
    for (int i = 0; i < newSize; i++)
    {
        table[i].state = SLOT_EMPTY;
    }
    numDeleted = 0;
    for (int i = 0; i < (int)oldTable.size(); i++)
    {
        if (oldTable[i].state == SLOT_USED)
        {
            int pos = hashFunction(oldTable[i].key);
            while (table[pos].state != SLOT_EMPTY)
            {
                pos = (pos + 1) % newSize;
            }
            table[pos] = oldTable[i];
        }
    }
}

void HashIndex::insert(const std::string &key, int row)
{
    int pos = findSlot(key);
    if (pos != -1)
    {
        table[pos].rows.push_back(row);
        numRows++;
        return;
    }
    if ((double)(numKeys + numDeleted + 1) / table.size() > 0.5)
    {
        grow();
    }
    pos = hashFunction(key);
    while (table[pos].state == SLOT_USED)
    {
        pos = (pos + 1) % table.size();
    }
    if (table[pos].state == SLOT_DELETED)
    {
        numDeleted--;
    }
    table[pos].key = key;
    table[pos].rows.clear();
    table[pos].rows.push_back(row);
    table[pos].state = SLOT_USED;
    numKeys++;
    numRows++;
}

void HashIndex::remove(const std::string &key, int row)
{
    int pos = findSlot(key);
    if (pos == -1)
    {
        return;
    }
    for (int i = 0; i < (int)table[pos].rows.size(); i++)
    {
        if (table[pos].rows[i] == row)
        {
            table[pos].rows.erase(table[pos].rows.begin() + i);
            numRows--;
            break;
        }
    }
    if (table[pos].rows.empty())
    {
        table[pos].state = SLOT_DELETED;
        table[pos].key = "";
        numKeys--;
        numDeleted++;
    }
}

void HashIndex::clear()
{
    table.clear();
    table.resize(START_SIZE);
    for (int i = 0; i < (int)table.size(); i++)
    {
        table[i].state = SLOT_EMPTY;
    }
    numKeys = 0;
    numDeleted = 0;
    numRows = 0;
}

std::vector<int> HashIndex::findExact(const std::string &key) const
{
    std::vector<int> result;
    int pos = findSlot(key);
    if (pos != -1)
    {
        result = table[pos].rows;
    }
    return result;
}

std::vector<int> HashIndex::findRange(const std::string &low, const std::string &high) const
{
    std::vector<int> result;
    return result;
}

std::vector<int> HashIndex::getSorted(bool ascending) const
{
    std::vector<int> result;
    return result;
}

std::vector<int> HashIndex::getTopK(int k, bool highest) const
{
    std::vector<int> result;
    return result;
}

bool HashIndex::supportsRange() const
{
    return false;
}

bool HashIndex::supportsOrder() const
{
    return false;
}

std::string HashIndex::getTypeName() const
{
    return "hash";
}

int HashIndex::getSize() const
{
    return numRows;
}

