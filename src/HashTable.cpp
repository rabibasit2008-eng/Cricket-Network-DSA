#include "HashTable.h"

namespace {

int hashId(int id, int tableSize) {
    int h = id % tableSize;
    return (h < 0) ? (h + tableSize) : h;
}

bool isPrime(int x) {
    if (x < 2) {
        return false;
    }
    if (x == 2) {
        return true;
    }
    if (x % 2 == 0) {
        return false;
    }
    for (int d = 3; d <= x / d; d += 2) {
        if (x % d == 0) {
            return false;
        }
    }
    return true;
}

int nextPrime(int minVal) {
    int candidate = (minVal <= 2) ? 2 : (minVal % 2 == 0 ? minVal + 1 : minVal);
    while (!isPrime(candidate)) {
        candidate += 2;
    }
    return candidate;
}

}  // namespace

HashTable::HashTable(int initialSize, bool enableResize)
    : table(nullptr),
      tableSize(initialSize > 0 ? initialSize : 1),
      count(0),
      autoResize(enableResize) {
    table = new Bucket*[tableSize];
    for (int i = 0; i < tableSize; ++i) {
        table[i] = nullptr;
    }
}

HashTable::~HashTable() {
    for (int i = 0; i < tableSize; ++i) {
        Bucket* curr = table[i];
        while (curr != nullptr) {
            Bucket* next = curr->next;
            delete curr;
            curr = next;
        }
    }
    delete[] table;
    table = nullptr;
    count = 0;
}

void HashTable::rehash(int newSize) {
    Bucket** nextTable = new Bucket*[newSize];
    for (int i = 0; i < newSize; ++i) {
        nextTable[i] = nullptr;
    }
    for (int i = 0; i < tableSize; ++i) {
        Bucket* curr = table[i];
        while (curr != nullptr) {
            Bucket* next = curr->next;
            int idx = hashId(curr->node->rec.id, newSize);
            curr->next = nextTable[idx];
            nextTable[idx] = curr;
            curr = next;
        }
    }
    delete[] table;
    table = nextTable;
    tableSize = newSize;
}

bool HashTable::insert(Node* n) {
    if (n == nullptr) {
        return false;
    }
    if (find(n->rec.id) != nullptr) {
        return false;
    }
    if (autoResize && (count + 1) * 4 > tableSize * 3) {
        rehash(nextPrime(tableSize * 2));
    }
    int idx = hashId(n->rec.id, tableSize);
    Bucket* b = new Bucket{n, table[idx]};
    table[idx] = b;
    ++count;
    return true;
}

Node* HashTable::find(int id) const {
    int idx = hashId(id, tableSize);
    Bucket* curr = table[idx];
    while (curr != nullptr) {
        if (curr->node != nullptr && curr->node->rec.id == id) {
            return curr->node;
        }
        curr = curr->next;
    }
    return nullptr;
}

int HashTable::size() const {
    return count;
}

int HashTable::bucketCount() const {
    return tableSize;
}
