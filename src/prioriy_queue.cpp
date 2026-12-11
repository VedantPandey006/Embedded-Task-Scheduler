// We are using insetion step of Insertion sort not yhe whole insertion sort

#include "priority_queue.h"

PriorityQueue::PriorityQueue(){
    size = 0;
}

bool PriorityQueue::enqueue(Task* task){
    // We cannot insert another task when the queue is full.
    if (isFull()){
        return false;
    }

    int position = size;

    // Move lower-priority tasks one position to the right.
    // Smaller priority number means higher priority.
    while (position > 0 && tasks[position - 1]->getPriority() > task->getPriority()){
        tasks[position] = tasks[position - 1];
        position--;
    }

    // Insert the new task at its correct priority position.
    tasks[position] = task;
    size++;
    return true;
}

Task* PriorityQueue::dequeue(){
    // Nothing can be removed from an empty queue.
    if (isEmpty()){
        return nullptr;
    }
    // Highest-priority task is always at index 0.
    Task* task = tasks[0];
    // Shift remaining tasks one position to the left.
    for (int i = 0; i < size - 1; i++){
        tasks[i] = tasks[i + 1];
    }
    size--;
    return task;
}

Task* PriorityQueue::peek() const{
    if (isEmpty()){
        return nullptr;
    }
    return tasks[0];
}

bool PriorityQueue::isEmpty() const{
    return size == 0;
}

bool PriorityQueue::isFull() const{
    return size == PRIORITY_QUEUE_SIZE;
}

int PriorityQueue::getSize() const{
    return size;
}