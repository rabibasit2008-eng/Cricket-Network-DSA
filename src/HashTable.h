#ifndef HASHTABLE_H
#define HASHTABLE_H
#include "LinkedList.h"

// Component 2 (Role 2). Separate chaining, hash = id mod tableSize.
// Buckets hold pointers to LinkedList nodes (no Record copies).
// tableSize is a constructor argument so a collision can be forced.
struct Bucket {
    Node* node;
    Bucket* next;
};

class HashTable {
    Bucket** table;
    int tableSize;
    int count;
    HashTable(const HashTable&);
    HashTable& operator=(const HashTable&);
public:
    explicit HashTable(int tableSize);
    ~HashTable();                 // frees buckets, NOT the list nodes
    bool insert(Node* n);         // false on duplicate id
    Node* find(int id) const;
    int size() const;
};

#endif
