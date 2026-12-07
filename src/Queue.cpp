#include "Queue.h"

Queue::Queue() : front(nullptr), back(nullptr), count(0) {}

Queue::~Queue() {
    while (front != nullptr) {
        QNode* next = front->next;
        delete front;
        front = next;
    }
    back = nullptr;
    count = 0;
}

void Queue::enqueue(int v) {
    QNode* node = new QNode{v, nullptr};
    if (back == nullptr) {
        front = node;
        back = node;
    } else {
        back->next = node;
        back = node;
    }
    ++count;
}

int Queue::dequeue() {
    if (front == nullptr) {
        return -1;
    }
    QNode* tmp = front;
    int val = tmp->value;
    front = front->next;
    if (front == nullptr) {
        back = nullptr;
    }
    delete tmp;
    --count;
    return val;
}

bool Queue::empty() const {
    return count == 0;
}
