#include "LinkedList.h"

LinkedList::LinkedList() : head(nullptr), tail(nullptr), count(0) {}

LinkedList::~LinkedList() {
    Node* curr = head;
    while (curr != nullptr) {
        Node* next = curr->next;
        delete curr;
        curr = next;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}

Node* LinkedList::insertTail(const Record& r) {
    Node* node = new Node{r, count, nullptr};
    if (head == nullptr) {
        head = node;
        tail = node;
    } else {
        tail->next = node;
        tail = node;
    }
    ++count;
    return node;
}

Node* LinkedList::findById(int id) const {
    Node* curr = head;
    while (curr != nullptr) {
        if (curr->rec.id == id) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

int LinkedList::size() const {
    return count;
}

Node* LinkedList::first() const {
    return head;
}
