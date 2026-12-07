#ifndef QUEUE_H
#define QUEUE_H

// Hand-built queue for BFS (part of Component 3). Linked, raw pointers.
struct QNode {
    int value;
    QNode* next;
};

class Queue {
    QNode* front;
    QNode* back;
    int count;
    Queue(const Queue&);
    Queue& operator=(const Queue&);
public:
    Queue();
    ~Queue();
    void enqueue(int v);
    int dequeue();        // caller checks empty() first
    bool empty() const;
};

#endif
