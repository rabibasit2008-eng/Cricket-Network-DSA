#include <cassert>
#include <iostream>
#include "../src/Queue.h"

namespace {

void testEmptyQueue() {
    Queue q;
    assert(q.empty() == true);
    assert(q.dequeue() == -1);
    assert(q.empty() == true);
}

void testSingleEnqueueDequeue() {
    Queue q;
    q.enqueue(42);
    assert(q.empty() == false);
    assert(q.dequeue() == 42);
    assert(q.empty() == true);
    assert(q.dequeue() == -1);
}

void testFifoOrderAndReuse() {
    Queue q;
    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    assert(q.dequeue() == 10);
    assert(q.dequeue() == 20);

    q.enqueue(40);
    q.enqueue(50);
    assert(q.dequeue() == 30);
    assert(q.dequeue() == 40);
    assert(q.dequeue() == 50);
    assert(q.empty() == true);

    // Re-enqueue after becoming empty
    q.enqueue(99);
    assert(q.empty() == false);
    assert(q.dequeue() == 99);
    assert(q.empty() == true);
}

void testLargeBatchAndPartialDrain() {
    Queue q;
    for (int i = 0; i < 100; ++i) {
        q.enqueue(i);
    }
    for (int i = 0; i < 60; ++i) {
        assert(q.dequeue() == i);
    }
    assert(q.empty() == false);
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
