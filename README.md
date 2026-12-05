# Mini Database Engine (Hash Table & AVL Tree Indexing)

**Course:** CSCE 1101 – Fundamentals of Computing II (The American University in Cairo)

**Dataset:** English Premier League 2024–25 Player Statistics (`premier_league_2024_25.txt`, 316 records)

## Overview

A custom C++ in-memory relational database engine supporting dynamic secondary indexing via a polymorphic `Index` Abstract Data Type (ADT). Users interact with the database through a custom text-based query language (interactively or via batch command scripts) to filter, sort, aggregate, and modify records while automatically leveraging Hash or AVL Tree indexes when available.

### Architecture & Index ADT

```mermaid
classDiagram
    class Database {
        -vector~FieldInfo~ schema
        -vector~Record~ records
        -IndexManager indexManager
        +loadFromFile(filename, errorMsg) bool
        +saveToFile(filename, errorMsg) bool
        +addRecord(values, message) bool
        +updateRecord(id, field, val, msg) bool
        +deleteRecord(id, message) bool
        +createIndex(field, kind, msg) bool
        +dropIndex(field, msg) bool
        +queryExact(field, val, err) vector~Record~
        +queryRange(field, min, max, err) vector~Record~
        +querySorted(field, asc, err) vector~Record~
        +queryTopK(k, field, high, err) vector~Record~
    }

    class IndexManager {
        -vector~IndexEntry~ indexes
        +createIndex(field, kind, numeric) bool
        +removeIndex(field) bool
        +hasIndex(field) bool
        +getIndex(field) Index*
        +addValue(field, key, row) void
        +removeValue(field, key, row) void
        +updateValue(field, oldKey, newKey, row) void
    }

    class Index {
        <<abstract>>
        +insert(key, row)* void
        +remove(key, row)* void
        +clear()* void
        +findExact(key)* vector~int~
        +findRange(low, high)* vector~int~
        +getSorted(ascending)* vector~int~
        +getTopK(k, highest)* vector~int~
        +supportsRange()* bool
        +supportsOrder()* bool
        +getTypeName()* string
        +getSize()* int
    }

    class HashIndex {
        -vector~Slot~ table
        -int numKeys
        -int numRows
        -hashFunction(key) int
        -grow() void
        +findExact(key) vector~int~
        +supportsRange() bool
        +supportsOrder() bool
    }

    class AVLIndex {
        -AVLTree tree
        +findExact(key) vector~int~
        +findRange(low, high) vector~int~
        +getSorted(ascending) vector~int~
        +getTopK(k, highest) vector~int~
        +getMin() vector~int~
        +getMax() vector~int~
        +printTree() void
    }

    class AVLTree {
        -AVLNode* root
        -int nodeCount
        -bool isNumeric
        -rotateLeft(x) AVLNode*
        -rotateRight(y) AVLNode*
        +insert(key, row) void
        +remove(key, row) void
        +findRange(low, high) vector~int~
        +getSorted(ascending) vector~int~
    }

    Database *-- IndexManager : owns
    IndexManager o-- Index : manages (0..N)
    Index <|-- HashIndex : implements
    Index <|-- AVLIndex : implements
    AVLIndex *-- AVLTree : wraps
```

* **`Database`**: Manages schema inference, pipe/CSV parsing, persistence, record CRUD with unique ID enforcement, query execution, and formatted table output.

* **`Index` (ADT)**: Pure virtual interface decoupling query execution from underlying index data structures.

* **`HashIndex`**: Custom open-addressing hash table with linear probing, tombstones (`SLOT_DELETED`), duplicate key buckets (`std::vector<int>`), and automatic rehashing at load factor `> 0.5` for $O(1)$ average exact-match lookups.

* **`AVLIndex` & `AVLTree`**: Self-balancing binary search tree supporting $O(\log n + k)$ range queries, in-order/reverse-order traversals, min/max, top-$k$ queries, and visual tree/height inspection.

* **`IndexManager`**: Coordinates active indexes across fields and keeps them synchronized on record insertions, updates, and deletions.

## Dataset Schema (`premier_league_2024_25.txt`)

Pipe-delimited (`|`) dataset containing **316** Premier League players across **6 fields**:

| Column | Field Name | Type | Description | 
| ----- | ----- | ----- | ----- | 
| 0 | `id` | Numeric (Unique) | Unique player record identifier (`1`–`316`) | 
| 1 | `name` | Text | Player full name | 
| 2 | `club` | Text | Premier League club name | 
| 3 | `position` | Text | Playing position (`GK`, `DF`, `MF`, `FW`) | 
| 4 | `age` | Numeric | Player age | 
| 5 | `goals` | Numeric | Goals scored in the 2024–25 season | 

## Compilation & Running

### Build (`g++`)

```bash
g++ -std=c++17 -Wall -Wextra main.cpp Database.cpp HashIndex.cpp IndexManager.cpp AVL/AVLIndex.cpp AVL/AVLTree.cpp -o minidb
```

### Run

```bash
./minidb
```

*(On Windows MINGW64/Git Bash, run `./minidb.exe`.)*

At the prompt, press **Enter** to load the default dataset (`premier_league_2024_25.txt`) or enter a custom filename.

## Query Language Reference

| Command | Syntax | Example | 
| ----- | ----- | ----- | 
| **Exact Match** | `FIND <field> = <value>` | `FIND club = Arsenal` | 
| **Numeric Range** | `RANGE <num_field> <min> <max>` | `RANGE goals 10 20` | 
| **Sort Records** | `SORT <field> <ASC|DESC>` | `SORT goals DESC` | 
| **Top-K Records** | `TOP <k> <field> <HIGH|LOW>` | `TOP 5 goals HIGH` | 
| **Min / Max** | `MIN <field>` / `MAX <field>` | `MAX goals` | 
| **Compound Filter** | `WHERE <f1> <op1> <v1> AND <f2> <op2> <v2>` | `WHERE club = Brentford AND goals >= 10` | 
| **Aggregations** | `STATS <num_field> [WHERE <field> <op> <val>]` | `STATS goals WHERE position = FW` | 
| **Add Record** | `ADD` | `ADD` *(prompts for each field)* | 
| **Update Record** | `UPDATE <id> <field> <new_value>` | `UPDATE 2 goals 15` | 
| **Delete Record** | `DELETE <id>` | `DELETE 316` | 
| **Create Index** | `CREATE INDEX <field> <HASH|AVL>` | `CREATE INDEX goals AVL` | 
| **Drop Index** | `DROP INDEX <field>` | `DROP INDEX goals` | 
| **List Indexes** | `INDEXES` | `INDEXES` | 
| **Inspect AVL Tree** | `INSPECT <field>` | `INSPECT goals` | 
| **Display Records** | `SHOW [n]` | `SHOW 10` | 
| **Batch Script** | `RUN <commands_file.txt>` | `RUN sample_commands.txt` | 
| **Save Dataset** | `SAVE` | `SAVE` | 
| **Help / Exit** | `HELP` / `EXIT` | `HELP` | 

*Note: Multi-word values must be wrapped in double quotes (e.g., `FIND club = "Aston Villa"`).*

## Repository Structure

```text
├── main.cpp                    # CLI loop, tokenizer, command dispatcher, design report
├── Database.h / Database.cpp   # Core storage, file I/O, CRUD, query routing, table printer
├── Index.h                     # Abstract Data Type (ADT) interface for all indexes
├── HashIndex.h / HashIndex.cpp # Custom open-addressing hash table index
├── AVL/
│   ├── AVLIndex.h / .cpp       # Index ADT adapter wrapping AVLTree
│   └── AVLTree.h / .cpp        # Custom self-balancing AVL tree implementation
├── IndexManager.h / .cpp       # Multi-index lifecycle & synchronization manager
├── premier_league_2024_25.txt  # 316-record Premier League dataset
├── sample_commands.txt         # 24 test queries demonstrating all features & error handling
└── README.md                   # Project overview and usage guide
```

## Team Members

* **Member 1:** \[Name 1\] — \[AUC ID 1\]

* **Member 2:** \[Name 2\] — \[AUC ID 2\]

* **Member 3:** \[Name 3\] — \[AUC ID 3\]