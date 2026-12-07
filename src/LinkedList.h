#ifndef LINKEDLIST_H
#define LINKEDLIST_H
#include "record.h"

// Component 1 (Role 1). Singly linked list, head + tail pointers.
// The ONE copy of the data: hash, graph and heap all point at these nodes.
struct Node {
    Record rec;
    int index;     // graph index = position in the list
    Node* next;
};

class LinkedList {
    Node* head;
    Node* tail;
    int count;
    LinkedList(const LinkedList&);            // no copying (raw ownership)
    LinkedList& operator=(const LinkedList&);
public:
    LinkedList();
    ~LinkedList();                            // frees every node
    Node* insertTail(const Record& r);        // O(1); returns the new node
    Node* findById(int id) const;             // O(n) scan
    int size() const;
    Node* first() const;                      // for traversal
};

#endif
