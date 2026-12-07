#include "HashTable.h"

namespace {

int hashId(int id, int tableSize) {
    int h = id % tableSize;
    return (h < 0) ? (h + tableSize) : h;
}

}  // namespace

HashTable::HashTable(int tableSize)
    : table(nullptr), tableSize(tableSize > 0 ? tableSize : 1), count(0) {
    table = new Bucket*[this->tableSize];
    for (int i = 0; i < this->tableSize; ++i) {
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

bool HashTable::insert(Node* n) {
    if (n == nullptr) {
        return false;
    }
    if (find(n->rec.id) != nullptr) {
        return false;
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
