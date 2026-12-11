#ifndef EMBEDDED_TASK_SCHEDULER_CIRCULAR_QUEUE_H
#define EMBEDDED_TASK_SCHEDULER_CIRCULAR_QUEUE_H

#include "task.h"

static const int CIRCULAR_QUEUE_SIZE = 10;

// Circular Queue stores pointers to Task objects.
// The queue reuses array positions by wrapping front and rear around.
class CircularQueue
{
private:
    Task* tasks[CIRCULAR_QUEUE_SIZE];

    int front;
    int rear;
    int size;

public:
    CircularQueue();

    bool enqueue(Task* task);
    Task* dequeue();
    Task* peek() const;

    bool isEmpty() const;
    bool isFull() const;

    int getSize() const;
};

#endif // EMBEDDED_TASK_SCHEDULER_CIRCULAR_QUEUE_H