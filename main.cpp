#include "database.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Splits a command line into tokens; supports double-quoted values like "The Matrix"
vector<string> tokenizeCommand(string line) {
    vector<string> tokens;
    string current = "";
    bool inQuotes = false;

    for (int i = 0; i < (int)line.length(); i++) {
        char ch = line[i];
        if (ch == '"') {
            inQuotes = !inQuotes;
        } else if (isspace(ch) && !inQuotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current = "";
            }
        } else {
            current += ch;
        }
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

bool parsePositiveInt(string s, int& outVal) {
    if (s.empty()) return false;
    long long val = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        if (!isdigit(s[i])) return false;
        val = val * 10 + (s[i] - '0');
        if (val > 1000000000LL) return false;
    }
    if (val < 1) return false;
    outVal = (int)val;
    return true;
}

bool parseDoubleSafe(string s, double& outVal) {
    if (s.empty()) return false;
    int start = 0;
    if (s[0] == '-' || s[0] == '+') {
        if ((int)s.length() == 1) return false;
        start = 1;
    }
    bool seenDot = false, seenDigit = false;
    for (int i = start; i < (int)s.length(); i++) {
        if (isdigit(s[i])) seenDigit = true;
        else if (s[i] == '.' && !seenDot) seenDot = true;
        else return false;
    }
    if (!seenDigit) return false;
    istringstream iss(s);
    iss >> outVal;
    return !iss.fail();
}

void printHelp(const Database& db) {
    cout << "\n==================== QUERY LANGUAGE HELP ====================\n";
    if (db.getFieldCount() > 0) {
        cout << "Loaded fields: ";
        for (int i = 0; i < db.getFieldCount(); i++) {
            if (i > 0) cout << ", ";
            cout << db.getFieldName(i) << (db.isFieldNumeric(i) ? " (num)" : " (text)");
        }
        cout << "\n-------------------------------------------------------------\n";
    }
    cout << "  FIND <field> = <value>\n"
         << "      Exact match search. Ex: FIND genre = Action\n\n"
         << "  RANGE <num_field> <min> <max>\n"
         << "      Numeric range search. Ex: RANGE rating 8.0 9.5\n\n"
         << "  SORT <field> <ASC|DESC>\n"
         << "      Sort all records. Ex: SORT year DESC\n\n"
         << "  TOP <k> <field> <HIGH|LOW>\n"
         << "      Top k highest or lowest. Ex: TOP 5 rating HIGH\n\n"
         << "  WHERE <f1> <op1> <v1> AND <f2> <op2> <v2>\n"
         << "      Two-field filter (=, !=, <, <=, >, >=).\n"
         << "      Ex: WHERE genre = Action AND rating >= 8.0\n\n"
         << "  STATS <num_field> [WHERE <field> <op> <val>]\n"
         << "      Count & average. Ex: STATS rating WHERE year >= 2015\n\n"
         << "  ADD\n"
         << "      Add a new record interactively (unique ID checked).\n\n"
         << "  UPDATE <id> <field> <new_value>\n"
         << "      Update a field. Ex: UPDATE 101 rating 9.1\n\n"
         << "  DELETE <id>\n"
         << "      Delete a record by ID. Ex: DELETE 101\n\n"
         << "  SHOW [n]\n"
         << "      Display all records (or first n). Ex: SHOW 10\n\n"
         << "  SAVE\n"
         << "      Save changes back to the dataset file.\n\n"
         << "  RUN <commands_file.txt>\n"
         << "      Run all commands in a text file. Ex: RUN queries.txt\n\n"
         << "  INDEXES\n"
         << "      Index status (hook for Hash Table & AVL indexes - F6).\n\n"
         << "  HELP / EXIT\n"
         << "=============================================================\n";
}

// Forward declaration so RUN <file> can execute commands recursively (with depth limit)
void executeCommand(Database& db, string& dataFile, string line, int depth);

void handleRunFile(Database& db, string& dataFile, string cmdFile, int depth) {
    if (depth > 3) {
        cout << "  [!] Nested RUN depth limit reached.\n";
        return;
    }
    ifstream inFile(cmdFile);
    if (!inFile.is_open()) {
        cout << "  [!] Could not open command file '" << cmdFile << "'.\n";
        return;
    }

    cout << "\n--- Running commands from '" << cmdFile << "' ---\n";
    string line;
    int cmdNum = 0;
    while (getline(inFile, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        line = Database::trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        cmdNum++;
        cout << "\n[" << cmdNum << "] > " << line << "\n";
        executeCommand(db, dataFile, line, depth + 1);
    }
    cout << "--- Finished '" << cmdFile << "' ---\n";
}

void handleInteractiveAdd(Database& db) {
    if (db.getFieldCount() == 0) {
        cout << "  [!] No dataset loaded.\n";
        return;
    }
    vector<string> vals;
    cout << "Enter values for each field:\n";
    for (int i = 0; i < db.getFieldCount(); i++) {
        cout << "  " << db.getFieldName(i)
             << (db.isFieldNumeric(i) ? " (number)" : " (text)") << ": ";
        string input;
        if (!getline(cin, input)) return;
        vals.push_back(Database::trim(input));
    }

    string msg;
    db.addRecord(vals, msg);
    cout << "  " << msg << "\n";
}

void executeCommand(Database& db, string& dataFile, string line, int depth) {
    vector<string> tokens = tokenizeCommand(line);
    if (tokens.empty()) return;

    string cmd = Database::toLower(tokens[0]);

    if (cmd == "help") {
        printHelp(db);
    } else if (cmd == "show") {
        vector<Record> all = db.getAllRecords();
        if ((int)tokens.size() >= 2) {
            int n = 0;
            if (!parsePositiveInt(tokens[1], n)) {
                cout << "  [!] Invalid count. Usage: SHOW [n]\n";
                return;
            }
            if ((int)all.size() > n) all.resize(n);
        }
        db.printRecordsTable(all);
    } else if (cmd == "find") {
        // FIND <field> = <value>
        if ((int)tokens.size() != 4 || tokens[2] != "=") {
            cout << "  [!] Invalid syntax. Usage: FIND <field> = <value>\n";
            return;
        }
        string err;
        vector<Record> res = db.queryExact(tokens[1], tokens[3], err);
        if (!err.empty()) cout << "  [!] " << err << "\n";
        else db.printRecordsTable(res);
    } else if (cmd == "range") {
        // RANGE <num_field> <min> <max>
        if ((int)tokens.size() != 4) {
            cout << "  [!] Invalid syntax. Usage: RANGE <num_field> <min> <max>\n";
            return;
        }
        double minVal = 0, maxVal = 0;
        if (!parseDoubleSafe(tokens[2], minVal) || !parseDoubleSafe(tokens[3], maxVal)) {
            cout << "  [!] Min and max must be valid numbers.\n";
            return;
        }
        string err;
        vector<Record> res = db.queryRange(tokens[1], minVal, maxVal, err);
        if (!err.empty()) cout << "  [!] " << err << "\n";
        else db.printRecordsTable(res);
    } else if (cmd == "sort") {
        // SORT <field> ASC|DESC
        if ((int)tokens.size() != 3) {
            cout << "  [!] Invalid syntax. Usage: SORT <field> <ASC|DESC>\n";
            return;
        }
        string order = Database::toLower(tokens[2]);
        if (order != "asc" && order != "desc") {
            cout << "  [!] Order must be ASC or DESC.\n";
            return;
        }
        string err;
        vector<Record> res = db.querySorted(tokens[1], order == "asc", err);
        if (!err.empty()) cout << "  [!] " << err << "\n";
        else db.printRecordsTable(res);
    } else if (cmd == "top") {
        // TOP <k> <field> HIGH|LOW
        if ((int)tokens.size() != 4) {
            cout << "  [!] Invalid syntax. Usage: TOP <k> <field> <HIGH|LOW>\n";
            return;
        }
        int k = 0;
        if (!parsePositiveInt(tokens[1], k)) {
            cout << "  [!] k must be a positive integer.\n";
            return;
        }
        string dir = Database::toLower(tokens[3]);
        if (dir != "high" && dir != "low") {
            cout << "  [!] Specify HIGH or LOW.\n";
            return;
        }
        string err;
        vector<Record> res = db.queryTopK(k, tokens[2], dir == "high", err);
        if (!err.empty()) cout << "  [!] " << err << "\n";
        else db.printRecordsTable(res);
    } else if (cmd == "where") {
        // WHERE <f1> <op1> <v1> AND <f2> <op2> <v2>
        if ((int)tokens.size() != 8 || Database::toLower(tokens[4]) != "and") {
            cout << "  [!] Invalid syntax. Usage: WHERE <f1> <op1> <v1> AND <f2> <op2> <v2>\n";
            return;
        }
        string err;
        vector<Record> res = db.queryTwoConditions(tokens[1], tokens[2], tokens[3],
                                                     tokens[5], tokens[6], tokens[7], err);
        if (!err.empty()) cout << "  [!] " << err << "\n";
        else db.printRecordsTable(res);
    } else if (cmd == "stats") {
        // STATS <num_field>  OR  STATS <num_field> WHERE <field> <op> <val>
        if ((int)tokens.size() != 2 &&
            !((int)tokens.size() == 6 && Database::toLower(tokens[2]) == "where")) {
            cout << "  [!] Invalid syntax. Usage: STATS <num_field> [WHERE <field> <op> <val>]\n";
            return;
        }
        bool hasCond = ((int)tokens.size() == 6);
        int count = 0;
        double avg = 0.0;
        string err;
        if (db.queryStats(tokens[1], hasCond,
                          hasCond ? tokens[3] : "",
                          hasCond ? tokens[4] : "",
                          hasCond ? tokens[5] : "",
                          count, avg, err)) {
            cout << "  Count: " << count << "\n";
            if (count > 0) {
                cout << "  Average (" << tokens[1] << "): " << fixed << setprecision(2) << avg << "\n";
            } else {
                cout << "  Average (" << tokens[1] << "): N/A (0 matching records)\n";
            }
        } else {
            cout << "  [!] " << err << "\n";
        }
    } else if (cmd == "add") {
        handleInteractiveAdd(db);
    } else if (cmd == "update") {
        // UPDATE <id> <field> <new_value>
        if ((int)tokens.size() != 4) {
            cout << "  [!] Invalid syntax. Usage: UPDATE <id> <field> <new_value>\n";
            return;
        }
        string msg;
        db.updateRecord(tokens[1], tokens[2], tokens[3], msg);
        cout << "  " << msg << "\n";
    } else if (cmd == "delete") {
        // DELETE <id>
        if ((int)tokens.size() != 2) {
            cout << "  [!] Invalid syntax. Usage: DELETE <id>\n";
            return;
        }
        string msg;
        db.deleteRecord(tokens[1], msg);
        cout << "  " << msg << "\n";
    } else if (cmd == "save") {
        string err;
        if (db.saveToFile(dataFile, err)) {
            cout << "  Saved " << db.size() << " records to '" << dataFile << "'.\n";
        } else {
            cout << "  [!] " << err << "\n";
        }
    } else if (cmd == "run") {
        if ((int)tokens.size() != 2) {
            cout << "  [!] Invalid syntax. Usage: RUN <commands_file.txt>\n";
            return;
        }
        handleRunFile(db, dataFile, tokens[1], depth);
    } else if (cmd == "indexes") {
        // TODO (F6): Hook up teammate's HashTable & AVLTree index status/creation here
        cout << "  Index management (F6) hook ready for Hash Table & AVL Tree indexes.\n";
    } else {
        cout << "  [!] Unknown command '" << tokens[0]
             << "'. Type HELP to see all commands and examples.\n";
    }
}

int main() {
    string dataFile = "dataset.csv";
    Database db;
    string err;

    cout << "==============================================\n";
    cout << "          Mini Database Query Console         \n";
    cout << "==============================================\n";

    cout << "Dataset filename (press Enter for 'dataset.csv'): ";
    string chosenFile;
    if (!getline(cin, chosenFile)) {
        return 0;
    }
    chosenFile = Database::trim(chosenFile);
    if (!chosenFile.empty()) {
        dataFile = chosenFile;
    }

    if (!db.loadFromFile(dataFile, err)) {
        cout << "[!] Warning: " << err << "\n";
    } else {
        cout << "Loaded " << db.size() << " records (" << db.getFieldCount()
             << " fields) from '" << dataFile << "'.\n";
    }
    cout << "Type HELP for commands, or EXIT to quit.\n";

    while (true) {
        cout << "\ndb> ";
        string line;
        if (!getline(cin, line)) {
            cout << "\nInput ended. Exiting.\n";
            break;
        }
        line = Database::trim(line);
        if (line.empty()) continue;

        if (Database::toLower(line) == "exit" || Database::toLower(line) == "quit") {
            if (db.hasUnsavedChanges()) {
                cout << "You have unsaved changes. Save to '" << dataFile << "' before exiting? (y/n): ";
                string ans;
                if (getline(cin, ans)) {
                    ans = Database::toLower(Database::trim(ans));
                    if (ans == "y" || ans == "yes") {
                        string saveErr;
                        if (db.saveToFile(dataFile, saveErr)) {
                            cout << "  Saved to '" << dataFile << "'.\n";
                        } else {
                            cout << "  [!] " << saveErr << "\n";
                        }
                    }
                }
            }
            cout << "Goodbye!\n";
            break;
        }

        executeCommand(db, dataFile, line, 0);
    }

    return 0;
}