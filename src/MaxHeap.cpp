#include "MaxHeap.h"

namespace {

bool higherPriority(const Node* a, const Node* b) {
    if (a->rec.odiMatches != b->rec.odiMatches) {
        return a->rec.odiMatches > b->rec.odiMatches;
    }
    return a->rec.id < b->rec.id;
}

void siftDown(Node** data, int count, int idx) {
    while (true) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int best = idx;

        if (left < count && higherPriority(data[left], data[best])) {
            best = left;
        }
        if (right < count && higherPriority(data[right], data[best])) {
            best = right;
        }
        if (best == idx) {
            break;
        }
        Node* tmp = data[idx];
        data[idx] = data[best];
        data[best] = tmp;
        idx = best;
    }
}

}  // namespace

MaxHeap::MaxHeap(int initialCapacity)
    : data(nullptr), capacity(initialCapacity > 0 ? initialCapacity : 0), count(0) {
    if (capacity > 0) {
        data = new Node*[capacity];
    }
}

MaxHeap::~MaxHeap() {
    delete[] data;
    data = nullptr;
    capacity = 0;
    count = 0;
}

void MaxHeap::buildFrom(const LinkedList& list) {
    int n = list.size();
    if (n > capacity) {
        delete[] data;
        capacity = n;
        data = new Node*[capacity];
    }
    count = 0;
    for (Node* curr = list.first(); curr != nullptr; curr = curr->next) {
        data[count++] = curr;
    }
    for (int i = count / 2 - 1; i >= 0; --i) {
        siftDown(data, count, i);
    }
}

Node* MaxHeap::extractMax() {
    if (count == 0) {
        return nullptr;
    }
    Node* top = data[0];
    data[0] = data[--count];
    if (count > 0) {
        siftDown(data, count, 0);
    }
    return top;
}

int MaxHeap::topK(int k, Node** out) const {
    if (k <= 0 || out == nullptr || count == 0) {
        return 0;
    }
    // Pop from a scratch copy so this heap keeps all of its elements.
    Node** tmp = new Node*[count];
    for (int i = 0; i < count; ++i) {
        tmp[i] = data[i];
    }
    int remaining = count;
    int got = 0;
    while (got < k && remaining > 0) {
        out[got++] = tmp[0];
        tmp[0] = tmp[--remaining];
        if (remaining > 0) {
            siftDown(tmp, remaining, 0);
        }
    }
    delete[] tmp;
    return got;
}

int MaxHeap::size() const {
    return count;
}