#include "Database.h"

#include "AVL/AVLIndex.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

Database::Database() {
    delimiter = ',';
    unsavedChanges = false;
}

string Database::trim(string s) {
    int start = 0;
    while (start < (int)s.length() && isspace(s[start])) {
        start++;
    }
    int end = (int)s.length() - 1;
    while (end >= start && isspace(s[end])) {
        end--;
    }
    if (start > end) {
        return "";
    }
    return s.substr(start, end - start + 1);
}

string Database::toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = tolower(s[i]);
    }
    return s;
}

// Checks if a string is a valid integer or decimal number
bool Database::parseNumber(string s, double& outVal) const {
    s = trim(s);
    if (s.empty()) return false;

    int start = 0;
    if (s[0] == '-' || s[0] == '+') {
        if ((int)s.length() == 1) return false;
        start = 1;
    }

    bool seenDot = false;
    bool seenDigit = false;
    for (int i = start; i < (int)s.length(); i++) {
        if (isdigit(s[i])) {
            seenDigit = true;
        } else if (s[i] == '.' && !seenDot) {
            seenDot = true;
        } else {
            return false;
        }
    }

    if (!seenDigit) return false;

    istringstream iss(s);
    iss >> outVal;
    return !iss.fail();
}

vector<string> Database::splitLine(string line, char delim) const {
    vector<string> parts;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == delim) {
            parts.push_back(trim(current));
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.push_back(trim(current));
    return parts;
}

int Database::findRecordIndexById(string id) const {
    string lowerId = toLower(trim(id));
    for (int i = 0; i < (int)records.size(); i++) {
        if (toLower(records[i].id) == lowerId) {
            return i;
        }
    }
    return -1;
}

bool Database::loadFromFile(string filename, string& errorMsg) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        errorMsg = "Could not open file '" + filename + "'.";
        return false;
    }

    schema.clear();
    records.clear();
    unsavedChanges = false;

    string headerLine;
    while (getline(inFile, headerLine)) {
        if (!headerLine.empty() && headerLine.back() == '\r') {
            headerLine.pop_back();
        }
        headerLine = trim(headerLine);
        if (!headerLine.empty() && headerLine[0] != '#') {
            break;
        }
    }

    if (headerLine.empty()) {
        errorMsg = "Dataset file is empty or missing a header row.";
        return false;
    }

    if (headerLine.find('|') != string::npos) {
        delimiter = '|';
    } else if (headerLine.find('\t') != string::npos) {
        delimiter = '\t';
    } else {
        delimiter = ',';
    }

    vector<string> firstParts = splitLine(headerLine, delimiter);
    if ((int)firstParts.size() < 2) {
        errorMsg = "File must have at least 2 columns (first column must be unique ID).";
        return false;
    }

    double firstIdCheck = 0;
    bool hasHeader = !parseNumber(firstParts[0], firstIdCheck);

    if (hasHeader) {
        for (int i = 0; i < (int)firstParts.size(); i++) {
            FieldInfo f;
            f.name = firstParts[i];
            f.isNumeric = false;
            schema.push_back(f);
        }
    } else {
        string defaults6[6] = {"id", "name", "club", "position", "age", "goals"};
        for (int i = 0; i < (int)firstParts.size(); i++) {
            FieldInfo f;
            if ((int)firstParts.size() == 6) {
                f.name = defaults6[i];
            } else {
                f.name = (i == 0) ? "id" : ("field" + to_string(i + 1));
            }
            f.isNumeric = false;
            schema.push_back(f);
        }
    }

    string line;
    bool firstRow = true;
    bool processFirstLineAsData = !hasHeader;
    while (processFirstLineAsData || getline(inFile, line)) {
        if (processFirstLineAsData) {
            line = headerLine;
            processFirstLineAsData = false;
        }
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        vector<string> vals = splitLine(line, delimiter);
        if ((int)vals.size() != (int)schema.size()) {
            continue;
        }

        if (firstRow) {
            for (int i = 1; i < (int)schema.size(); i++) {
                double dummy = 0;
                if (parseNumber(vals[i], dummy)) {
                    schema[i].isNumeric = true;
                }
            }
            firstRow = false;
        }

        if (findRecordIndexById(vals[0]) != -1) {
            continue;
        }

        Record rec;
        rec.id = vals[0];
        rec.values = vals;
        records.push_back(rec);
    }

    inFile.close();
    rebuildAllIndexes();
    return true;
}

bool Database::saveToFile(string filename, string& errorMsg) {
    if (schema.empty()) {
        errorMsg = "No dataset schema loaded to save.";
        return false;
    }

    ofstream outFile(filename);
    if (!outFile.is_open()) {
        errorMsg = "Could not open '" + filename + "' for writing.";
        return false;
    }

    // Write header
    for (int i = 0; i < (int)schema.size(); i++) {
        if (i > 0) outFile << delimiter;
        outFile << schema[i].name;
    }
    outFile << "\n";

    // Write all records
    for (int i = 0; i < (int)records.size(); i++) {
        for (int j = 0; j < (int)records[i].values.size(); j++) {
            if (j > 0) outFile << delimiter;
            outFile << records[i].values[j];
        }
        outFile << "\n";
    }

    outFile.close();
    unsavedChanges = false;
    return true;
}

int Database::getFieldIndex(string fieldName) const {
    string target = toLower(trim(fieldName));
    for (int i = 0; i < (int)schema.size(); i++) {
        if (toLower(schema[i].name) == target) {
            return i;
        }
    }
    return -1;
}

bool Database::isFieldNumeric(int fieldIdx) const {
    if (fieldIdx < 0 || fieldIdx >= (int)schema.size()) return false;
    return schema[fieldIdx].isNumeric;
}

int Database::getFieldCount() const {
    return (int)schema.size();
}

string Database::getFieldName(int fieldIdx) const {
    if (fieldIdx < 0 || fieldIdx >= (int)schema.size()) return "";
    return schema[fieldIdx].name;
}

int Database::size() const {
    return (int)records.size();
}

bool Database::hasUnsavedChanges() const {
    return unsavedChanges;
}

const vector<Record>& Database::getAllRecords() const {
    return records;
}

// F2: Add record
bool Database::addRecord(const vector<string>& values, string& message) {
    if (schema.empty()) {
        message = "No dataset loaded.";
        return false;
    }
    if ((int)values.size() != (int)schema.size()) {
        message = "Expected " + to_string(schema.size()) + " fields, but got " +
                  to_string(values.size()) + ".";
        return false;
    }

    string newId = trim(values[0]);
    if (newId.empty()) {
        message = "Record ID cannot be empty.";
        return false;
    }
    if (findRecordIndexById(newId) != -1) {
        message = "Record ID '" + newId + "' already exists. IDs must be unique.";
        return false;
    }

    for (int i = 1; i < (int)schema.size(); i++) {
        if (trim(values[i]).empty()) {
            message = "Field '" + schema[i].name + "' cannot be empty.";
            return false;
        }
        if (schema[i].isNumeric) {
            double num = 0;
            if (!parseNumber(values[i], num)) {
                message = "Field '" + schema[i].name + "' must be a valid number.";
                return false;
            }
        }
    }

    Record rec;
    rec.id = newId;
    rec.values = values;
    int newRow = (int)records.size();
    records.push_back(rec);
    unsavedChanges = true;

    for (int col = 0; col < (int)schema.size(); col++) {
        string canonical = toLower(schema[col].name);
        if (indexManager.hasIndex(canonical)) {
            indexManager.addValue(canonical, normalizeKey(col, rec.values[col]), newRow);
        }
    }

    message = "Added record with ID '" + newId + "'.";
    return true;
}

// F2: Update record
bool Database::updateRecord(string id, string fieldName, string newValue, string& message) {
    int recIdx = findRecordIndexById(id);
    if (recIdx == -1) {
        message = "No record found with ID '" + id + "'.";
        return false;
    }

    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        message = "Unknown field '" + fieldName + "'.";
        return false;
    }

    newValue = trim(newValue);
    if (newValue.empty()) {
        message = "New value cannot be empty.";
        return false;
    }

    if (fieldIdx == 0) {
        int existing = findRecordIndexById(newValue);
        if (existing != -1 && existing != recIdx) {
            message = "Cannot change ID to '" + newValue + "' because that ID already exists.";
            return false;
        }
        records[recIdx].id = newValue;
    }

    if (schema[fieldIdx].isNumeric) {
        double num = 0;
        if (!parseNumber(newValue, num)) {
            message = "Field '" + schema[fieldIdx].name + "' must be a valid number.";
            return false;
        }
    }

    string canonical = toLower(schema[fieldIdx].name);
    string oldKey = normalizeKey(fieldIdx, records[recIdx].values[fieldIdx]);
    string newKey = normalizeKey(fieldIdx, newValue);

    records[recIdx].values[fieldIdx] = newValue;
    unsavedChanges = true;

    if (indexManager.hasIndex(canonical)) {
        indexManager.updateValue(canonical, oldKey, newKey, recIdx);
    }

    message = "Updated '" + schema[fieldIdx].name + "' for record '" + records[recIdx].id + "'.";
    return true;
}

// F2: Delete record
bool Database::deleteRecord(string id, string& message) {
    int recIdx = findRecordIndexById(id);
    if (recIdx == -1) {
        message = "No record found with ID '" + id + "'.";
        return false;
    }

    string removedId = records[recIdx].id;
    records.erase(records.begin() + recIdx);
    unsavedChanges = true;

    rebuildAllIndexes();

    message = "Deleted record '" + removedId + "'.";
    return true;
}

// Shared condition evaluator (=, !=, <, <=, >, >=)
bool Database::matchesCondition(const Record& rec, int fieldIdx, string op, string val) const {
    if (fieldIdx < 0 || fieldIdx >= (int)schema.size()) return false;

    if (schema[fieldIdx].isNumeric) {
        double recNum = 0, targetNum = 0;
        if (!parseNumber(rec.values[fieldIdx], recNum) || !parseNumber(val, targetNum)) {
            return false;
        }
        if (op == "=") return recNum == targetNum;
        if (op == "!=") return recNum != targetNum;
        if (op == "<") return recNum < targetNum;
        if (op == "<=") return recNum <= targetNum;
        if (op == ">") return recNum > targetNum;
        if (op == ">=") return recNum >= targetNum;
        return false;
    } else {
        string a = toLower(rec.values[fieldIdx]);
        string b = toLower(trim(val));
        if (op == "=") return a == b;
        if (op == "!=") return a != b;
        if (op == "<") return a < b;
        if (op == "<=") return a <= b;
        if (op == ">") return a > b;
        if (op == ">=") return a >= b;
        return false;
    }
}

// F7: Exact match on a field
vector<Record> Database::queryExact(string fieldName, string targetValue, string& errorMsg) const {
    vector<Record> result;
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        errorMsg = "Unknown field '" + fieldName + "'.";
        return result;
    }

    string canonical = toLower(schema[fieldIdx].name);
    Index* idx = indexManager.getIndex(canonical);
    if (idx != nullptr) {
        cout << "  [Search method: " << idx->getTypeName() << " index on '"
             << schema[fieldIdx].name << "']\n";
        vector<int> rows = idx->findExact(normalizeKey(fieldIdx, targetValue));
        for (int i = 0; i < (int)rows.size(); i++) {
            if (rows[i] >= 0 && rows[i] < (int)records.size()) {
                result.push_back(records[rows[i]]);
            }
        }
        return result;
    }

    cout << "  [Search method: Full table scan]\n";
    for (int i = 0; i < (int)records.size(); i++) {
        if (matchesCondition(records[i], fieldIdx, "=", targetValue)) {
            result.push_back(records[i]);
        }
    }
    return result;
}

// F7: Range of values on a numeric field
vector<Record> Database::queryRange(string fieldName, double minVal, double maxVal, string& errorMsg) const {
    vector<Record> result;
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        errorMsg = "Unknown field '" + fieldName + "'.";
        return result;
    }
    if (!schema[fieldIdx].isNumeric) {
        errorMsg = "Field '" + schema[fieldIdx].name + "' is not numeric.";
        return result;
    }
    if (minVal > maxVal) {
        errorMsg = "Minimum value cannot be greater than maximum value.";
        return result;
    }

    string canonical = toLower(schema[fieldIdx].name);
    Index* idx = indexManager.getIndex(canonical);
    if (idx != nullptr && idx->supportsRange()) {
        cout << "  [Search method: " << idx->getTypeName() << " index range search on '"
             << schema[fieldIdx].name << "']\n";
        ostringstream lowStream, highStream;
        lowStream << minVal;
        highStream << maxVal;
        vector<int> rows = idx->findRange(lowStream.str(), highStream.str());
        for (int i = 0; i < (int)rows.size(); i++) {
            if (rows[i] >= 0 && rows[i] < (int)records.size()) {
                result.push_back(records[rows[i]]);
            }
        }
        return result;
    }

    cout << "  [Search method: Full table scan]\n";
    for (int i = 0; i < (int)records.size(); i++) {
        double val = 0;
        if (parseNumber(records[i].values[fieldIdx], val)) {
            if (val >= minVal && val <= maxVal) {
                result.push_back(records[i]);
            }
        }
    }
    return result;
}

// F7: All records sorted by a field (ascending or descending) using simple insertion sort
vector<Record> Database::querySorted(string fieldName, bool ascending, string& errorMsg) const {
    vector<Record> result;
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        errorMsg = "Unknown field '" + fieldName + "'.";
        return result;
    }

    string canonical = toLower(schema[fieldIdx].name);
    Index* idx = indexManager.getIndex(canonical);
    if (idx != nullptr && idx->supportsOrder()) {
        cout << "  [Search method: " << idx->getTypeName() << " index ordered traversal on '"
             << schema[fieldIdx].name << "']\n";
        vector<int> rows = idx->getSorted(ascending);
        for (int i = 0; i < (int)rows.size(); i++) {
            if (rows[i] >= 0 && rows[i] < (int)records.size()) {
                result.push_back(records[rows[i]]);
            }
        }
        return result;
    }

    cout << "  [Search method: Full table scan + insertion sort]\n";
    result = records;
    bool numeric = schema[fieldIdx].isNumeric;

    for (int i = 1; i < (int)result.size(); i++) {
        Record key = result[i];
        int j = i - 1;

        while (j >= 0) {
            bool moveRight = false;
            if (numeric) {
                double a = 0, b = 0;
                parseNumber(result[j].values[fieldIdx], a);
                parseNumber(key.values[fieldIdx], b);
                moveRight = ascending ? (a > b) : (a < b);
            } else {
                string a = toLower(result[j].values[fieldIdx]);
                string b = toLower(key.values[fieldIdx]);
                moveRight = ascending ? (a > b) : (a < b);
            }

            if (moveRight) {
                result[j + 1] = result[j];
                j--;
            } else {
                break;
            }
        }
        result[j + 1] = key;
    }

    return result;
}

// F7: Top K highest or lowest values of a field
vector<Record> Database::queryTopK(int k, string fieldName, bool highest, string& errorMsg) const {
    if (k < 1) {
        errorMsg = "k must be at least 1.";
        return {};
    }

    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        errorMsg = "Unknown field '" + fieldName + "'.";
        return {};
    }

    string canonical = toLower(schema[fieldIdx].name);
    Index* idx = indexManager.getIndex(canonical);
    if (idx != nullptr && idx->supportsOrder()) {
        cout << "  [Search method: " << idx->getTypeName() << " index top-K traversal on '"
             << schema[fieldIdx].name << "']\n";
        vector<int> rows = idx->getTopK(k, highest);
        vector<Record> result;
        for (int i = 0; i < (int)rows.size(); i++) {
            if (rows[i] >= 0 && rows[i] < (int)records.size()) {
                result.push_back(records[rows[i]]);
            }
        }
        return result;
    }

    vector<Record> sorted = querySorted(fieldName, !highest, errorMsg);
    if (!errorMsg.empty()) {
        return {};
    }

    if ((int)sorted.size() > k) {
        sorted.resize(k);
    }
    return sorted;
}

// F7: Query combining conditions on two different fields
vector<Record> Database::queryTwoConditions(string field1, string op1, string val1,
                                            string field2, string op2, string val2,
                                            string& errorMsg) const {
    vector<Record> result;
    int idx1 = getFieldIndex(field1);
    int idx2 = getFieldIndex(field2);

    if (idx1 == -1) {
        errorMsg = "Unknown first field '" + field1 + "'.";
        return result;
    }
    if (idx2 == -1) {
        errorMsg = "Unknown second field '" + field2 + "'.";
        return result;
    }
    if (idx1 == idx2) {
        errorMsg = "Please specify two different fields.";
        return result;
    }

    string validOps[6] = {"=", "!=", "<", "<=", ">", ">="};
    bool ok1 = false, ok2 = false;
    for (int i = 0; i < 6; i++) {
        if (op1 == validOps[i]) ok1 = true;
        if (op2 == validOps[i]) ok2 = true;
    }
    if (!ok1 || !ok2) {
        errorMsg = "Supported operators are: =, !=, <, <=, >, >=";
        return result;
    }

    string canon1 = toLower(schema[idx1].name);
    string canon2 = toLower(schema[idx2].name);
    Index* index1 = (op1 == "=") ? indexManager.getIndex(canon1) : nullptr;
    Index* index2 = (op2 == "=") ? indexManager.getIndex(canon2) : nullptr;

    if (index1 != nullptr) {
        cout << "  [Search method: " << index1->getTypeName() << " index on '"
             << schema[idx1].name << "' + filter on '" << schema[idx2].name << "']\n";
        vector<int> candidates = index1->findExact(normalizeKey(idx1, val1));
        for (int i = 0; i < (int)candidates.size(); i++) {
            int r = candidates[i];
            if (r >= 0 && r < (int)records.size() && matchesCondition(records[r], idx2, op2, val2)) {
                result.push_back(records[r]);
            }
        }
        return result;
    }

    if (index2 != nullptr) {
        cout << "  [Search method: " << index2->getTypeName() << " index on '"
             << schema[idx2].name << "' + filter on '" << schema[idx1].name << "']\n";
        vector<int> candidates = index2->findExact(normalizeKey(idx2, val2));
        for (int i = 0; i < (int)candidates.size(); i++) {
            int r = candidates[i];
            if (r >= 0 && r < (int)records.size() && matchesCondition(records[r], idx1, op1, val1)) {
                result.push_back(records[r]);
            }
        }
        return result;
    }

    cout << "  [Search method: Full table scan]\n";
    for (int i = 0; i < (int)records.size(); i++) {
        if (matchesCondition(records[i], idx1, op1, val1) &&
            matchesCondition(records[i], idx2, op2, val2)) {
            result.push_back(records[i]);
        }
    }
    return result;
}

// F7: Count and average of a numeric field over records matching a condition
bool Database::queryStats(string targetField, bool hasCondition,
                          string condField, string condOp, string condVal,
                          int& outCount, double& outAverage, string& errorMsg) const {
    int targetIdx = getFieldIndex(targetField);
    if (targetIdx == -1) {
        errorMsg = "Unknown field '" + targetField + "'.";
        return false;
    }
    if (!schema[targetIdx].isNumeric) {
        errorMsg = "Field '" + schema[targetIdx].name + "' is not numeric.";
        return false;
    }

    int condIdx = -1;
    if (hasCondition) {
        condIdx = getFieldIndex(condField);
        if (condIdx == -1) {
            errorMsg = "Unknown condition field '" + condField + "'.";
            return false;
        }
        if (condOp != "=" && condOp != "!=" && condOp != "<" &&
            condOp != "<=" && condOp != ">" && condOp != ">=") {
            errorMsg = "Supported operators are: =, !=, <, <=, >, >=";
            return false;
        }
    }

    outCount = 0;
    double sum = 0.0;

    if (hasCondition && condOp == "=") {
        string canonCond = toLower(schema[condIdx].name);
        Index* idx = indexManager.getIndex(canonCond);
        if (idx != nullptr) {
            cout << "  [Search method: " << idx->getTypeName() << " index on '"
                 << schema[condIdx].name << "']\n";
            vector<int> rows = idx->findExact(normalizeKey(condIdx, condVal));
            for (int i = 0; i < (int)rows.size(); i++) {
                int r = rows[i];
                if (r >= 0 && r < (int)records.size()) {
                    double val = 0;
                    if (parseNumber(records[r].values[targetIdx], val)) {
                        sum += val;
                        outCount++;
                    }
                }
            }
            outAverage = (outCount > 0) ? (sum / outCount) : 0.0;
            return true;
        }
    }

    cout << "  [Search method: Full table scan]\n";
    for (int i = 0; i < (int)records.size(); i++) {
        if (!hasCondition || matchesCondition(records[i], condIdx, condOp, condVal)) {
            double val = 0;
            if (parseNumber(records[i].values[targetIdx], val)) {
                sum += val;
                outCount++;
            }
        }
    }

    outAverage = (outCount > 0) ? (sum / outCount) : 0.0;
    return true;
}

// F8: Display records in a clean, readable table
void Database::printRecordsTable(const vector<Record>& list) const {
    if (schema.empty()) {
        cout << "  No dataset loaded.\n";
        return;
    }
    if (list.empty()) {
        cout << "  (0 matching records)\n";
        return;
    }

    // Calculate column widths so everything lines up cleanly
    vector<int> widths(schema.size(), 0);
    for (int col = 0; col < (int)schema.size(); col++) {
        widths[col] = (int)schema[col].name.length();
    }
    for (int row = 0; row < (int)list.size(); row++) {
        for (int col = 0; col < (int)schema.size(); col++) {
            int len = (int)list[row].values[col].length();
            if (len > widths[col]) {
                widths[col] = len;
            }
        }
    }
    for (int col = 0; col < (int)widths.size(); col++) {
        if (widths[col] > 28) widths[col] = 28; // Cap overly wide text columns
        widths[col] += 2;
    }

    // Print header
    cout << "\n";
    for (int col = 0; col < (int)schema.size(); col++) {
        cout << left << setw(widths[col]) << schema[col].name;
    }
    cout << "\n";
    for (int col = 0; col < (int)schema.size(); col++) {
        for (int s = 0; s < widths[col] - 1; s++) cout << "-";
        cout << " ";
    }
    cout << "\n";

    // Print rows
    for (int row = 0; row < (int)list.size(); row++) {
        for (int col = 0; col < (int)schema.size(); col++) {
            string cell = list[row].values[col];
            if ((int)cell.length() > widths[col] - 2) {
                cell = cell.substr(0, widths[col] - 5) + "...";
            }
            cout << left << setw(widths[col]) << cell;
        }
        cout << "\n";
    }
    cout << "  Total: " << list.size() << " record(s)\n";
}


string Database::normalizeKey(int fieldIdx, const string& rawVal) const {
    string trimmed = trim(rawVal);
    if (fieldIdx >= 0 && fieldIdx < (int)schema.size() && schema[fieldIdx].isNumeric) {
        return trimmed;
    }
    return toLower(trimmed);
}

void Database::rebuildAllIndexes() {
    indexManager.clearAll();
    int count = indexManager.getIndexCount();
    for (int idx = 0; idx < count; idx++) {
        string canonicalField = indexManager.getFieldAt(idx);
        int col = getFieldIndex(canonicalField);
        if (col == -1) continue;
        for (int row = 0; row < (int)records.size(); row++) {
            indexManager.addValue(canonicalField, normalizeKey(col, records[row].values[col]), row);
        }
    }
}

bool Database::createIndex(string fieldName, string kind, string& message) {
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        message = "Unknown field '" + fieldName + "'.";
        return false;
    }
    string canonical = toLower(schema[fieldIdx].name);
    string lowerKind = toLower(trim(kind));
    if (lowerKind != "hash" && lowerKind != "avl") {
        message = "Index type must be HASH or AVL.";
        return false;
    }
    if (indexManager.hasIndex(canonical)) {
        message = "An index already exists on field '" + schema[fieldIdx].name + "'.";
        return false;
    }
    if (!indexManager.createIndex(canonical, lowerKind, schema[fieldIdx].isNumeric)) {
        message = "Failed to create index on '" + schema[fieldIdx].name + "'.";
        return false;
    }
    for (int row = 0; row < (int)records.size(); row++) {
        indexManager.addValue(canonical, normalizeKey(fieldIdx, records[row].values[fieldIdx]), row);
    }
    message = "Created " + lowerKind + " index on field '" + schema[fieldIdx].name +
              "' (" + to_string(records.size()) + " records indexed).";
    return true;
}

bool Database::dropIndex(string fieldName, string& message) {
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        message = "Unknown field '" + fieldName + "'.";
        return false;
    }
    string canonical = toLower(schema[fieldIdx].name);
    if (!indexManager.removeIndex(canonical)) {
        message = "No active index exists on field '" + schema[fieldIdx].name + "'.";
        return false;
    }
    message = "Removed index on field '" + schema[fieldIdx].name + "'.";
    return true;
}

void Database::printIndexesStatus() const {
    int count = indexManager.getIndexCount();
    if (count == 0) {
        cout << "  No active indexes. Use: CREATE INDEX <field> <HASH|AVL>\n";
        return;
    }
    cout << "\nActive Indexes (" << count << "):\n";
    for (int i = 0; i < count; i++) {
        string field = indexManager.getFieldAt(i);
        Index* idx = indexManager.getIndex(field);
        if (idx == nullptr) continue;
        cout << "  - " << field << " (" << idx->getTypeName()
             << ", indexed rows: " << idx->getSize() << ")\n";
    }
}

bool Database::inspectIndex(string fieldName, string& errorMsg) const {
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        errorMsg = "Unknown field '" + fieldName + "'.";
        return false;
    }
    Index* idx = indexManager.getIndex(toLower(schema[fieldIdx].name));
    if (idx == nullptr) {
        errorMsg = "No active index on field '" + schema[fieldIdx].name + "'.";
        return false;
    }
    AVLIndex* avl = dynamic_cast<AVLIndex*>(idx);
    if (avl == nullptr) {
        cout << "  Hash index on '" << schema[fieldIdx].name << "' (entries: " << idx->getSize() << ").\n";
        return true;
    }
    avl->printTree();
    return true;
}

vector<Record> Database::queryMinMax(string fieldName, bool getMax, string& errorMsg) const {
    vector<Record> result;
    int fieldIdx = getFieldIndex(fieldName);
    if (fieldIdx == -1) {
        errorMsg = "Unknown field '" + fieldName + "'.";
        return result;
    }

    string canonical = toLower(schema[fieldIdx].name);
    Index* idx = indexManager.getIndex(canonical);
    AVLIndex* avl = dynamic_cast<AVLIndex*>(idx);
    if (avl != nullptr) {
        cout << "  [Search method: AVL index " << (getMax ? "max" : "min")
             << " lookup on '" << schema[fieldIdx].name << "']\n";
        vector<int> rows = getMax ? avl->getMax() : avl->getMin();
        for (int i = 0; i < (int)rows.size(); i++) {
            if (rows[i] >= 0 && rows[i] < (int)records.size()) {
                result.push_back(records[rows[i]]);
            }
        }
        return result;
    }

    cout << "  [Search method: Full table scan]\n";
    if (records.empty()) return result;

    bool numeric = schema[fieldIdx].isNumeric;
    int bestIdx = 0;
    for (int i = 1; i < (int)records.size(); i++) {
        bool isBetter = false;
        if (numeric) {
            double bestNum = 0, currNum = 0;
            parseNumber(records[bestIdx].values[fieldIdx], bestNum);
            parseNumber(records[i].values[fieldIdx], currNum);
            isBetter = getMax ? (currNum > bestNum) : (currNum < bestNum);
        } else {
            string bestStr = toLower(records[bestIdx].values[fieldIdx]);
            string currStr = toLower(records[i].values[fieldIdx]);
            isBetter = getMax ? (currStr > bestStr) : (currStr < bestStr);
        }
        if (isBetter) bestIdx = i;
    }

    string targetVal = records[bestIdx].values[fieldIdx];
    for (int i = 0; i < (int)records.size(); i++) {
        if (matchesCondition(records[i], fieldIdx, "=", targetVal)) {
            result.push_back(records[i]);
        }
    }
    return result;
}