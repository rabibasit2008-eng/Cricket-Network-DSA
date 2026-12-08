#include <cassert>
#include <iostream>
#include "../src/LinkedList.h"
#include "../src/MaxHeap.h"

namespace {

Record makeRec(int id, const char* name, int matches) {
    return Record{id, name, "Testland", "Batter", matches, 100, 25.0, 0};
}

void testEmptyHeap() {
    LinkedList empty;
    MaxHeap h(4);
    h.buildFrom(empty);
    assert(h.size() == 0);
    assert(h.extractMax() == nullptr);
    Node* out[3];
    assert(h.topK(3, out) == 0);
}

void testBuildAndExtractOrder() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 50));
    list.insertTail(makeRec(2, "B", 200));
    list.insertTail(makeRec(3, "C", 120));
    list.insertTail(makeRec(4, "D", 300));

    MaxHeap h(4);
    h.buildFrom(list);
    assert(h.size() == 4);

    assert(h.extractMax()->rec.id == 4);
    assert(h.extractMax()->rec.id == 2);
    assert(h.extractMax()->rec.id == 3);
    assert(h.extractMax()->rec.id == 1);
    assert(h.extractMax() == nullptr);
}

void testTieBreakByLowerId() {
    LinkedList list;
    list.insertTail(makeRec(26, "Murali", 350));
    list.insertTail(makeRec(23, "Dhoni", 350));
    list.insertTail(makeRec(40, "Other", 350));
    list.insertTail(makeRec(22, "Sachin", 463));

    MaxHeap h(4);
    h.buildFrom(list);

    Node* out[4];
    int got = h.topK(4, out);
    assert(got == 4);
    assert(out[0]->rec.id == 22);
    assert(out[1]->rec.id == 23);
    assert(out[2]->rec.id == 26);
    assert(out[3]->rec.id == 40);
}

void testTopKClampedToSize() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 10));
    list.insertTail(makeRec(2, "B", 30));

    MaxHeap h(2);
    h.buildFrom(list);
    Node* out[5];
    int got = h.topK(5, out);
    assert(got == 2);
    assert(out[0]->rec.id == 2);
    assert(out[1]->rec.id == 1);
    assert(h.size() == 2);
}

void testTopKPreservesHeapAndAllowsRepeat() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 100));
    list.insertTail(makeRec(2, "B", 300));
    list.insertTail(makeRec(3, "C", 200));

    MaxHeap h(3);
    h.buildFrom(list);

    Node* out1[2];
    assert(h.topK(2, out1) == 2);
    assert(out1[0]->rec.id == 2);
    assert(out1[1]->rec.id == 3);
    assert(h.size() == 3);

    Node* out2[2];
    assert(h.topK(2, out2) == 2);
    assert(out2[0]->rec.id == 2);
    assert(out2[1]->rec.id == 3);

    assert(h.extractMax()->rec.id == 2);
    assert(h.extractMax()->rec.id == 3);
    assert(h.extractMax()->rec.id == 1);
    assert(h.size() == 0);
}

}  // namespace

int main() {
    testEmptyHeap();
    testBuildAndExtractOrder();
    testTieBreakByLowerId();
    testTopKClampedToSize();
    testTopKPreservesHeapAndAllowsRepeat();
    std::cout << "test_heap: 5/5 tests passed\n";
    return 0;
}
