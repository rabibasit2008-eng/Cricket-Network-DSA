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

MaxHeap::MaxHeap(int capacity)
    : data(nullptr), capacity(capacity > 0 ? capacity : 0), count(0) {
    if (this->capacity > 0) {
        data = new Node*[this->capacity];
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

int MaxHeap::topK(int k, Node** out) {
    if (k <= 0 || out == nullptr) {
        return 0;
    }
    int got = 0;
    while (got < k && count > 0) {
        out[got++] = extractMax();
    }
    return got;
}

int MaxHeap::size() const {
    return count;
}
