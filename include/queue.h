#ifndef EMBEDDED_TASK_SCHEDULER_QUEUE_H
#define EMBEDDED_TASK_SCHEDULER_QUEUE_H

#include "task.h"

// Maximum number of tasks that our queue can store.
static const int MAX_QUEUE_SIZE = 10;

// Array-based FIFO queue for storing Task objects.
class Queue{
private:

    // Array used to store the tasks.
    Task* tasks[MAX_QUEUE_SIZE];       // pointer used

    // Index of the first task in the queue.
    int front;

    // Index where the next task will be inserted.
    int rear;

    // Number of tasks currently present in the queue.
    int size;

public:

    // Constructor initializes an empty queue.
    Queue();

    // Adds a task to the rear of the queue.
    bool enqueue(Task* task);

    // Removes and returns the task at the front.
    Task* dequeue();

    // Returns the task at the front without removing it.
    Task* peek() const;

    // Checks whether the queue contains no tasks.
    bool isEmpty() const;

    // Checks whether the queue has reached its maximum capacity.
    bool isFull() const;

    // Returns the current number of tasks in the queue.
    int getSize() const;
};

#endif