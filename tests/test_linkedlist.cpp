#include "check.h"
#include <iostream>
#include "../src/LinkedList.h"

namespace {

Record makeRec(int id, const char* name, int matches) {
    return Record{id, name, "Testland", "Batter", matches, matches * 30, 40.0, 0};
}

void testEmptyList() {
    LinkedList list;
    CHECK(list.size() == 0);
    CHECK(list.first() == nullptr);
    CHECK(list.findById(1) == nullptr);
}

// Plan T2: findById on an existing ID returns the right record.
void testSingleRecord() {
    LinkedList list;
    Node* n = list.insertTail(makeRec(10, "Player A", 50));
    CHECK(n != nullptr);
    CHECK(list.size() == 1);
    CHECK(n->index == 0);
    CHECK(n->next == nullptr);
    CHECK(list.first() == n);
    CHECK(list.findById(10) == n);
    CHECK(list.findById(10)->rec.name == "Player A");
}

// Plan T1: insert 3 records -> size is 3 and traversal order is insertion order.
void testMultipleInsertsAndTraversal() {
    LinkedList list;
    Node* n0 = list.insertTail(makeRec(5, "P5", 10));
    Node* n1 = list.insertTail(makeRec(12, "P12", 20));
    Node* n2 = list.insertTail(makeRec(3, "P3", 30));

    CHECK(list.size() == 3);
    CHECK(n0->index == 0 && n1->index == 1 && n2->index == 2);
    CHECK(list.first() == n0);
    CHECK(n0->next == n1);
    CHECK(n1->next == n2);
    CHECK(n2->next == nullptr);
    CHECK(list.findById(12) == n1);
    CHECK(list.findById(3) == n2);
}

// Plan T3: findById on a missing ID returns null.
void testMissingIdReturnsNull() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 10));
    list.insertTail(makeRec(2, "B", 20));
    CHECK(list.findById(999) == nullptr);
    CHECK(list.findById(0) == nullptr);
}

}  // namespace

int main() {
    testEmptyList();
    testSingleRecord();
    testMultipleInsertsAndTraversal();
    testMissingIdReturnsNull();
    std::cout << "test_linkedlist: 4/4 tests passed\n";
    return 0;
}
