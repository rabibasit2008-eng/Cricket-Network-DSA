#include "check.h"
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
    CHECK(h.size() == 0);
    CHECK(h.extractMax() == nullptr);
    Node* out[3];
    CHECK(h.topK(3, out) == 0);
}

// Plan T14: extractMax returns the player with the most matches (then the rest in order).
void testBuildAndExtractOrder() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 50));
    list.insertTail(makeRec(2, "B", 200));
    list.insertTail(makeRec(3, "C", 120));
    list.insertTail(makeRec(4, "D", 300));

    MaxHeap h(4);
    h.buildFrom(list);
    CHECK(h.size() == 4);

    CHECK(h.extractMax()->rec.id == 4);
    CHECK(h.extractMax()->rec.id == 2);
    CHECK(h.extractMax()->rec.id == 3);
    CHECK(h.extractMax()->rec.id == 1);
    CHECK(h.extractMax() == nullptr);
}

// Plan T16: equal match counts are ordered by lower id.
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
    CHECK(got == 4);
    CHECK(out[0]->rec.id == 22);
    CHECK(out[1]->rec.id == 23);
    CHECK(out[2]->rec.id == 26);
    CHECK(out[3]->rec.id == 40);
}

// Plan T17: topK with K larger than the record count returns all records.
void testTopKClampedToSize() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 10));
    list.insertTail(makeRec(2, "B", 30));

    MaxHeap h(2);
    h.buildFrom(list);
    Node* out[5];
    int got = h.topK(5, out);
    CHECK(got == 2);
    CHECK(out[0]->rec.id == 2);
    CHECK(out[1]->rec.id == 1);
    CHECK(h.size() == 2);
}

// Plan T15: Top-5 order equals a hand-computed ranking.
// Hand ranking of the 7 records below by matches (ties -> lower id):
// id 22 (463), id 25 (448), id 24 (404), id 37 (356), id 23 (350; beats id 26 on id).
void testTop5MatchesHandRanking() {
    LinkedList list;
    list.insertTail(makeRec(7, "Babar", 142));
    list.insertTail(makeRec(26, "Murali", 350));
    list.insertTail(makeRec(22, "Sachin", 463));
    list.insertTail(makeRec(37, "Wasim", 356));
    list.insertTail(makeRec(23, "Dhoni", 350));
    list.insertTail(makeRec(25, "Mahela", 448));
    list.insertTail(makeRec(24, "Sanga", 404));
    MaxHeap h(list.size());
    h.buildFrom(list);
    Node* out[5];
    CHECK(h.topK(5, out) == 5);
    const int expected[5] = {22, 25, 24, 37, 23};
    for (int i = 0; i < 5; ++i) {
        CHECK(out[i]->rec.id == expected[i]);
    }
}

void testTopKPreservesHeapAndAllowsRepeat() {
    LinkedList list;
    list.insertTail(makeRec(1, "A", 100));
    list.insertTail(makeRec(2, "B", 300));
    list.insertTail(makeRec(3, "C", 200));

    MaxHeap h(3);
    h.buildFrom(list);

    Node* out1[2];
    CHECK(h.topK(2, out1) == 2);
    CHECK(out1[0]->rec.id == 2);
    CHECK(out1[1]->rec.id == 3);
    CHECK(h.size() == 3);

    Node* out2[2];
    CHECK(h.topK(2, out2) == 2);
    CHECK(out2[0]->rec.id == 2);
    CHECK(out2[1]->rec.id == 3);

    CHECK(h.extractMax()->rec.id == 2);
    CHECK(h.extractMax()->rec.id == 3);
    CHECK(h.extractMax()->rec.id == 1);
    CHECK(h.size() == 0);
}

}  // namespace

int main() {
    testEmptyHeap();
    testBuildAndExtractOrder();
    testTieBreakByLowerId();
    testTop5MatchesHandRanking();
    testTopKClampedToSize();
    testTopKPreservesHeapAndAllowsRepeat();
    std::cout << "test_heap: 6/6 tests passed\n";
    return 0;
}
