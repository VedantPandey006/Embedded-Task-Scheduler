#include "circular_queue.h"

CircularQueue::CircularQueue(){
    front = 0;
    rear = 0;
    size = 0;
}

bool CircularQueue::enqueue(Task* task){
    // We cannot insert another task when all positions are occupied.
    if (isFull()){
        return false;
    }

    tasks[rear] = task;
    // Move rear to the next position.
    // Modulo makes the index wrap back to 0 after the last position.
    rear = (rear + 1) % CIRCULAR_QUEUE_SIZE;
    size++;
    return true;
}

Task* CircularQueue::dequeue(){
    // Nothing can be removed from an empty queue.
    if (isEmpty()){
        return nullptr;
    }

    Task* task = tasks[front];

    // Move front to the next position in circular order.
    front = (front + 1) % CIRCULAR_QUEUE_SIZE;
    size--;
    return task;
}

Task* CircularQueue::peek() const{
    if (isEmpty()){
        return nullptr;
    }
    return tasks[front];
}

bool CircularQueue::isEmpty() const{
    return size == 0;
}

bool CircularQueue::isFull() const{
    return size == CIRCULAR_QUEUE_SIZE;
}

int CircularQueue::getSize() const{
    return size;
}