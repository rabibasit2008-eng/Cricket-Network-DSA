#include "check.h"
#include <iostream>
#include "../src/Queue.h"

namespace {

void testEmptyQueue() {
    Queue q;
    CHECK(q.empty() == true);
    CHECK(q.dequeue() == -1);
    CHECK(q.empty() == true);
}

void testSingleEnqueueDequeue() {
    Queue q;
    q.enqueue(42);
    CHECK(q.empty() == false);
    CHECK(q.dequeue() == 42);
    CHECK(q.empty() == true);
    CHECK(q.dequeue() == -1);
}

void testFifoOrderAndReuse() {
    Queue q;
    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    CHECK(q.dequeue() == 10);
    CHECK(q.dequeue() == 20);

    q.enqueue(40);
    q.enqueue(50);
    CHECK(q.dequeue() == 30);
    CHECK(q.dequeue() == 40);
    CHECK(q.dequeue() == 50);
    CHECK(q.empty() == true);

    // Re-enqueue after becoming empty
    q.enqueue(99);
    CHECK(q.empty() == false);
    CHECK(q.dequeue() == 99);
    CHECK(q.empty() == true);
}

void testLargeBatchAndPartialDrain() {
    Queue q;
    for (int i = 0; i < 100; ++i) {
        q.enqueue(i);
    }
    for (int i = 0; i < 60; ++i) {
        CHECK(q.dequeue() == i);
    }
    CHECK(q.empty() == false);
    // Remaining 40 nodes must be freed cleanly by ~Queue().
}

}  // namespace

int main() {
    testEmptyQueue();
    testSingleEnqueueDequeue();
    testFifoOrderAndReuse();
    testLargeBatchAndPartialDrain();
    std::cout << "test_queue: 4/4 tests passed\n";
    return 0;
}
