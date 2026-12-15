#include "check.h"
#include <iostream>
#include "../src/LinkedList.h"
#include "../src/HashTable.h"

namespace {

Record makeRec(int id, const char* name) {
    return Record{id, name, "Testland", "Batter", 10, 100, 25.0, 0};
}

void testEmptyTable() {
    HashTable ht(7);
    CHECK(ht.size() == 0);
    CHECK(ht.find(1) == nullptr);
    CHECK(ht.insert(nullptr) == false);
}

void testForcedCollision() {
    LinkedList list;
    Node* n1 = list.insertTail(makeRec(1, "One"));
    Node* n4 = list.insertTail(makeRec(4, "Four"));
    Node* n7 = list.insertTail(makeRec(7, "Seven"));

    // All of 1, 4, 7 hash to bucket 1 when tableSize == 3
    HashTable ht(3);
    CHECK(ht.insert(n1) == true);
    CHECK(ht.insert(n4) == true);
    CHECK(ht.insert(n7) == true);
    CHECK(ht.size() == 3);

    CHECK(ht.find(1) == n1);
    CHECK(ht.find(4) == n4);
    CHECK(ht.find(7) == n7);
    CHECK(ht.find(4)->rec.name == "Four");
}

void testDuplicateInsertRejected() {
    LinkedList list;
    Node* n1 = list.insertTail(makeRec(7, "Original"));
    Node* n2 = list.insertTail(makeRec(7, "Duplicate"));

    HashTable ht(5);
    CHECK(ht.insert(n1) == true);
    CHECK(ht.insert(n2) == false);
    CHECK(ht.size() == 1);
    CHECK(ht.find(7) == n1);
}

void testMissingId() {
    LinkedList list;
    Node* n1 = list.insertTail(makeRec(1, "One"));
    Node* n4 = list.insertTail(makeRec(4, "Four"));

    HashTable ht(3);
    ht.insert(n1);
    ht.insert(n4);

    CHECK(ht.find(10) == nullptr);  // same collided bucket 1, absent
    CHECK(ht.find(2) == nullptr);   // empty bucket 2, absent
}

void testAutoResizePreservesAllKeys() {
    LinkedList list;
    HashTable ht(7, true);
    const int n = 1000;
    for (int i = 1; i <= n; ++i) {
        Node* node = list.insertTail(makeRec(i * 13 + 5, "Player"));
        CHECK(ht.insert(node) == true);
    }
    CHECK(ht.size() == n);
    CHECK(ht.bucketCount() > 7);
    CHECK(ht.insert(list.first()) == false);  // duplicate still rejected after rehash
    for (Node* cur = list.first(); cur != nullptr; cur = cur->next) {
        CHECK(ht.find(cur->rec.id) == cur);
    }
}

}  // namespace

int main() {
    testEmptyTable();
    testForcedCollision();
    testDuplicateInsertRejected();
    testMissingId();
    testAutoResizePreservesAllKeys();
    std::cout << "test_hashtable: 5/5 tests passed\n";
    return 0;
}
