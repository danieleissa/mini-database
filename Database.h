#ifndef DATABASE_H
#define DATABASE_H

#include "IndexManager.h"
#include <string>
#include <vector>

using namespace std;

// Describes one column in the dataset (e.g. "price", numeric = true)
struct FieldInfo {
    string name;
    bool isNumeric;
};

// Represents one row/record in the database
struct Record {
    string id;               // Unique ID (always column 0)
    vector<string> values;   // All column values in order
};

class Database {
private:
    vector<FieldInfo> schema;
    vector<Record> records;
    char delimiter;
    bool unsavedChanges;

    bool parseNumber(string s, double& outVal) const;
    vector<string> splitLine(string line, char delim) const;
    int findRecordIndexById(string id) const;

    IndexManager indexManager;
    string normalizeKey(int fieldIdx, const string& rawVal) const;
    void rebuildAllIndexes();

public:
    Database();

    // String helpers
    static string toLower(string s);
    static string trim(string s);

    // F1: Load & Save dataset file (auto-detects ',' or '|' delimiter from header)
    bool loadFromFile(string filename, string& errorMsg);
    bool saveToFile(string filename, string& errorMsg);

    // Schema & status helpers
    int getFieldIndex(string fieldName) const;
    bool isFieldNumeric(int fieldIdx) const;
    int getFieldCount() const;
    string getFieldName(int fieldIdx) const;
    int size() const;
    bool hasUnsavedChanges() const;
    const vector<Record>& getAllRecords() const;

    // F2: Record Management (unique IDs enforced)
    bool addRecord(const vector<string>& values, string& message);
    bool updateRecord(string id, string fieldName, string newValue, string& message);
    bool deleteRecord(string id, string& message);

    // F7: Query operations
    vector<Record> queryExact(string fieldName, string targetValue, string& errorMsg) const;
    vector<Record> queryRange(string fieldName, double minVal, double maxVal, string& errorMsg) const;
    vector<Record> querySorted(string fieldName, bool ascending, string& errorMsg) const;
    vector<Record> queryTopK(int k, string fieldName, bool highest, string& errorMsg) const;
    vector<Record> queryTwoConditions(string field1, string op1, string val1,
                                      string field2, string op2, string val2,
                                      string& errorMsg) const;
    bool queryStats(string targetField, bool hasCondition,
                    string condField, string condOp, string condVal,
                    int& outCount, double& outAverage, string& errorMsg) const;

    // Shared condition evaluator (=, !=, <, <=, >, >=)
    bool matchesCondition(const Record& rec, int fieldIdx, string op, string val) const;

    // F8: Print records in a clean, aligned console table
    void printRecordsTable(const vector<Record>& list) const;

    bool createIndex(string fieldName, string kind, string& message);
    bool dropIndex(string fieldName, string& message);
    void printIndexesStatus() const;
    bool inspectIndex(string fieldName, string& errorMsg) const;
    vector<Record> queryMinMax(string fieldName, bool getMax, string& errorMsg) const;
};

#endif