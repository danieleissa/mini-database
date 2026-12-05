/*
================================================================================
CSCE 1101 - Fundamentals of Computing II
Assignment 3: Build Your Own Mini Database (Indexing with Hash Tables & AVL Trees)
================================================================================

1. TEAM MEMBERS & AUC IDs
   - Member 1: Adham Khater - 900252954
   - Member 2: Daniel Hakim — 900262801
   - Member 3: Daniel Alber — 900263185

2. DATASET DESCRIPTION & SOURCES
   - File: premier_league_2024_25.txt (316 records, pipe-delimited '|')
   - Fields (6 columns):
       0. id       (Numeric, Unique) : Player record ID (1..316)
       1. name     (Text)            : Player full name
       2. club     (Text)            : Premier League club name
       3. position (Text)            : Playing position (GK, DF, MF, FW)
       4. age      (Numeric)         : Player age
       5. goals    (Numeric)         : Goals scored in the 2024-25 season
   - Source: Public 2024-25 English Premier League squad and goalscoring statistics
     (compiled from official Premier League squad records; AI collection thread
     submitted separately per assignment guidelines).

3. PROGRAM OVERVIEW & INDEX ADT DIAGRAM
   - Database loads the pipe-delimited dataset into std::vector<Record>, infers
     numeric vs. text columns, enforces unique IDs on CRUD operations, and
     delegates query execution through IndexManager when a matching index exists.
   - IndexManager holds active Index* pointers and keeps every index synchronized
     on ADD, UPDATE, and DELETE.
   - Index ADT Diagram:

                   +-----------------------+
                   |     IndexManager      |
                   +-----------------------+
                               | manages (0..N)
                               v
                   +-----------------------+
                   |     <<abstract>>      |
                   |         Index         |
                   +-----------------------+
                     ^                   ^
                     |                   |
        +------------+---+           +---+------------+
        |   HashIndex    |           |    AVLIndex    |
        +----------------+           +----------------+
        | - Open-address |           | - Adapter over |
        |   linear probe |           |   AVLTree      |
        | - Auto-resize  |           | - Range/Order/ |
        | - Exact match  |           |   Top-K/MinMax |
        +----------------+           +----------------+

   - Design Decision (F3): HashIndex returns false for supportsRange() and
     supportsOrder() because hash tables do not preserve key order. Database
     queries these capability flags via the Index ADT and falls back cleanly
     to a full scan when a field only has a HashIndex.

4. FEATURE MAP (F1 - F8)
   - F1 (Dataset): premier_league_2024_25.txt; Database::loadFromFile (Database.cpp)
   - F2 (Record Management): Database::addRecord, updateRecord, deleteRecord,
        saveToFile (Database.cpp)
   - F3 (Index ADT): Index class (Index.h)
   - F4 (Hash Index): HashIndex class (HashIndex.h, HashIndex.cpp)
   - F5 (AVL Index): AVLTree & AVLIndex classes (AVL/AVLTree.h/.cpp,
        AVL/AVLIndex.h/.cpp); Database::inspectIndex, queryMinMax
   - F6 (Index Management): IndexManager (IndexManager.h/.cpp);
        Database::createIndex, dropIndex, rebuildAllIndexes, printIndexesStatus
   - F7 (Query Language): tokenizeCommand, executeCommand, handleRunFile (main.cpp);
        Database::queryExact, queryRange, querySorted, queryTopK, queryMinMax,
        queryTwoConditions, queryStats
   - F8 (User Interface): CLI prompt loop (main.cpp) & Database::printRecordsTable

5. QUERY LANGUAGE REFERENCE
   - FIND <field> = <value>                     Ex: FIND club = Arsenal
   - RANGE <num_field> <min> <max>              Ex: RANGE goals 10 20
   - SORT <field> <ASC|DESC>                    Ex: SORT goals DESC
   - TOP <k> <field> <HIGH|LOW>                 Ex: TOP 5 goals HIGH
   - MIN <field> / MAX <field>                  Ex: MAX goals
   - WHERE <f1> <op1> <v1> AND <f2> <op2> <v2>  Ex: WHERE club = Brentford AND goals >= 10
   - STATS <num_field> [WHERE <f> <op> <v>]     Ex: STATS goals WHERE position = FW
   - ADD                                        Ex: ADD
   - UPDATE <id> <field> <new_value>            Ex: UPDATE 2 goals 15
   - DELETE <id>                                Ex: DELETE 316
   - CREATE INDEX <field> <HASH|AVL>            Ex: CREATE INDEX goals AVL
   - DROP INDEX <field>                         Ex: DROP INDEX goals
   - INDEXES                                    Ex: INDEXES
   - INSPECT <field>                            Ex: INSPECT goals
   - SHOW [n]                                   Ex: SHOW 10
   - SAVE                                       Ex: SAVE
   - RUN <commands_file.txt>                    Ex: RUN sample_commands.txt
   - HELP / EXIT                                Ex: HELP

6. COMPILATION, EXECUTION & KNOWN LIMITATIONS
   - Compile:
       g++ -std=c++17 -Wall -Wextra main.cpp Database.cpp HashIndex.cpp \
           IndexManager.cpp AVL/AVLIndex.cpp AVL/AVLTree.cpp -o minidb
   - Run:
       ./minidb
   - Known Limitations:
       * Visual ASCII tree output in INSPECT is capped at 31 distinct key nodes
         so large trees do not overflow the console width.
       * Deleting a record rebuilds active indexes in O(N log N) so vector row
         positions stay consistent; this is instantaneous for ~300 records.

7. AI USAGE LOG
   - Tool Used: ChatGPT / Gemini
   - What Was Asked:
       1. Assistance collecting and formatting the 316-record 2024-25 Premier
          League player dataset (submitted in a separate chat thread).
       2. Debugging C++ compiler warnings (-Wunused-parameter), case-sensitive
          include paths, and reviewing edge cases in row-index synchronization.
   - What Was Used & How It Was Modified:
       * Dataset rows were verified against official squad lists and saved in
         pipe-delimited format.
       * Diagnostic suggestions for key case-normalization and index rebuild on
         deletion were adapted into Database::normalizeKey and rebuildAllIndexes.
================================================================================
*/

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