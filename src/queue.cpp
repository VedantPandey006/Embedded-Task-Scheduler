#include "queue.h"

// Constructor
// Creates an empty queue.
Queue::Queue()
{
    front = 0;
    rear = 0;
    size = 0;
}

// Adds a task to the rear of the queue.
bool Queue::enqueue(Task* task)
{
    // If the queue is full, the task cannot be added.
    if (isFull())
    {
        return false;
    }

    // Store the task at the current rear position.
    tasks[rear] = task;

    // Move rear to the next position.
    rear++;

    // One more task is now present in the queue.
    size++;

    return true;
}

// Removes and returns the task at the front of the queue.
Task* Queue::dequeue()
{
    // Nothing can be removed from an empty queue.
    if (isEmpty())
    {
        return nullptr;
    }

    // Save the task currently at the front.
    Task* task = tasks[front];

    // Move front to the next task.
    front++;

    // One task has been removed.
    size--;

    return task;
}

// Returns the task at the front without removing it.
Task* Queue::peek() const
{
    // An empty queue has no front task.
    if (isEmpty())
    {
        return nullptr;
    }

    return tasks[front];
}

// Returns true if the queue contains no tasks.
bool Queue::isEmpty() const
{
    return size == 0;
}

// Returns true if the queue has reached maximum capacity.
bool Queue::isFull() const
{
    return size == MAX_QUEUE_SIZE;
}

// Returns the number of tasks currently in the queue.
int Queue::getSize() const
{
    return size;
}