#include <cassert>
#include <iostream>
#include "../src/LinkedList.h"

namespace {

Record makeRec(int id, const char* name, int matches) {
    return Record{id, name, "Testland", "Batter", matches, matches * 30, 40.0, 0};
}

void testEmptyList() {
    LinkedList list;
    assert(list.size() == 0);
    assert(list.first() == nullptr);
    assert(list.findById(1) == nullptr);
}

void testSingleRecord() {
    LinkedList list;
    Node* n = list.insertTail(makeRec(10, "Player A", 50));
    assert(n != nullptr);
    assert(list.size() == 1);
    assert(n->index == 0);
    assert(n->next == nullptr);
    assert(list.first() == n);
    assert(list.findById(10) == n);
    assert(list.findById(10)->rec.name == "Player A");
}

void testMultipleInsertsAndTraversal() {
    LinkedList list;
    Node* n0 = list.insertTail(makeRec(5, "P5", 10));
    Node* n1 = list.insertTail(makeRec(12, "P12", 20));
    Node* n2 = list.insertTail(makeRec(3, "P3", 30));

    assert(list.size() == 3);
    assert(n0->index == 0 && n1->index == 1 && n2->index == 2);
    assert(list.first() == n0);
    assert(n0->next == n1);
    assert(n1->next == n2);
    assert(n2->next == nullptr);
    assert(list.findById(12) == n1);
    assert(list.findById(3) == n2);
}

void testMissingIdReturnsNull() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 10));
    list.insertTail(makeRec(2, "B", 20));
    assert(list.findById(999) == nullptr);
    assert(list.findById(0) == nullptr);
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
