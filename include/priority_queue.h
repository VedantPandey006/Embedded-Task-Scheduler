#ifndef EMBEDDED_TASK_SCHEDULER_PRIORITY_QUEUE_H
#define EMBEDDED_TASK_SCHEDULER_PRIORITY_QUEUE_H

#include "task.h"

static const int PRIORITY_QUEUE_SIZE = 10;

// Priority Queue keeps tasks ordered according to their priority.
// Smaller priority number means higher priority.
class PriorityQueue{
private:
    Task* tasks[PRIORITY_QUEUE_SIZE];
    int size;

public:
    PriorityQueue();

    bool enqueue(Task* task);
    Task* dequeue();
    Task* peek() const;

    bool isEmpty() const;
    bool isFull() const;

    int getSize() const;
};
#endif // EMBEDDED_TASK_SCHEDULER_PRIORITY_QUEUE_H