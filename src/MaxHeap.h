#ifndef MAXHEAP_H
#define MAXHEAP_H
#include "LinkedList.h"

// Component 4, Track A (Role 3). Array-based max-heap of Node pointers.
// Key = odiMatches; ties broken by LOWER id (deterministic output).
class MaxHeap {
    Node** data;
    int capacity;
    int count;
    MaxHeap(const MaxHeap&);
    MaxHeap& operator=(const MaxHeap&);
public:
    explicit MaxHeap(int capacity);
    ~MaxHeap();                              // frees the array, NOT the nodes
    void buildFrom(const LinkedList& list);  // bottom-up, O(n)
    Node* extractMax();                      // O(log n); nullptr if empty
    int topK(int k, Node** out) const;       // fills out[], returns how many (preserves heap)
    int size() const;
};

#endif
