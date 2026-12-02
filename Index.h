#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <vector>

// Index is the interface (ADT) every index follows. An index is built on one field
// and stores only row numbers, not the records themselves. The rest of the program
// uses indexes only through this class, so one kind can replace another.
class Index
{
public:
    virtual ~Index() {}
    // add or remove one record
    virtual void insert(const std::string &key, int row) = 0;
    virtual void remove(const std::string &key, int row) = 0;
    virtual void clear() = 0;

    // exact match: all rows whose field equals the key
    virtual std::vector<int> findExact(const std::string &key) const = 0;
    virtual std::vector<int> findRange(const std::string &low, const std::string &high) const = 0;
    virtual std::vector<int> getSorted(bool ascending) const = 0;
    virtual std::vector<int> getTopK(int k, bool highest) const = 0;
    virtual bool supportsRange() const = 0;
    virtual bool supportsOrder() const = 0;
    virtual std::string getTypeName() const = 0;
    virtual int getSize() const = 0;
};

#endif