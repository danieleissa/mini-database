#ifndef HASHINDEX_H
#define HASHINDEX_H

#include <string>
#include <vector>
#include "Index.h"

const int SLOT_EMPTY = 0;
const int SLOT_USED = 1;
const int SLOT_DELETED = 2;

struct Slot
{
    std::string key;
    std::vector<int> rows;
    int state;
};
class HashIndex : public Index
{
private:
    std::vector<Slot> table;
    int numKeys;
    int numDeleted;
    int numRows;

    int hashFunction(const std::string &key) const;
    int findSlot(const std::string &key) const;
    void grow();

public:
    HashIndex();
    void insert(const std::string &key, int row) override;
    void remove(const std::string &key, int row) override;
    void clear() override;

    std::vector<int> findExact(const std::string &key) const override;
    std::vector<int> findRange(const std::string &low, const std::string &high) const override;
    std::vector<int> getSorted(bool ascending) const override;
    std::vector<int> getTopK(int k, bool highest) const override;

    bool supportsRange() const override;
    bool supportsOrder() const override;
    std::string getTypeName() const override;
    int getSize() const override;
};

#endif