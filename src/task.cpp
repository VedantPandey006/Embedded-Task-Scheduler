#include "task.h"

// Constructor: initializes all properties of a newly created task.
Task::Task(int id,
           std::string name,
           int priority,
           unsigned long arrivalTime,
           unsigned long executionTime,
           unsigned long deadline)
{
    this->id = id;
    this->name = name;
    this->priority = priority;
    this->arrivalTime = arrivalTime;
    this->executionTime = executionTime;
    this->deadline = deadline;
    this->remainingTime = executionTime;

    // Every new task starts in the CREATED state.
    this->state = TaskState::CREATED;
}

// Returns the unique ID of the task.
int Task::getId() const{
    return id;
}

// Returns the name of the task.
std::string Task::getName() const{
    return name;
}

// Returns the priority of the task.
int Task::getPriority() const{
    return priority;
}

// Returns the time at which the task arrived.
unsigned long Task::getArrivalTime() const{
    return arrivalTime;
}

// Returns the total execution time required by the task.
unsigned long Task::getExecutionTime() const{
    return executionTime;
}

// Returns the deadline of the task.
unsigned long Task::getDeadline() const{
    return deadline;
}

// Returns the current state of the task.
TaskState Task::getState() const{
    return state;
}

unsigned long Task::getCompletionTime() const{
    return completionTime;
}

unsigned long Task::getTurnaroundTime() const{
    return turnaroundTime;
}

unsigned long Task::getWaitingTime() const{
    return waitingTime;
}

unsigned long Task::getRemainingTime() const{
    return remainingTime;
}

unsigned long Task::getSuspensionTime() const{
    return suspensionTime;
}

int Task::getSuspensionCount() const{
    return suspensionCount;
}

int Task::getEmergencyPreemptionCount() const{
    return emergencyPreemptionCount;
}
// Changes the priority of the task.
// This will become useful when we implement adaptive scheduling.
void Task::setPriority(int priority){
    this->priority = priority;
}

// Changes the current state of the task.
void Task::setState(TaskState state){
    this->state = state;
}

void Task::setCompletionTime(unsigned long completionTime){
    this->completionTime = completionTime;
}

void Task::setTurnaroundTime(unsigned long turnaroundTime){
    this->turnaroundTime = turnaroundTime;
}

void Task::setWaitingTime(unsigned long waitingTime){
    this->waitingTime = waitingTime;
}

// Reduces the remaining execution time of the task.
// It never allows remainingTime to become negative.
void Task::reduceRemainingTime(unsigned long time){
    if (time >= remainingTime){
        remainingTime = 0;
    }
    else{
        remainingTime -= time;
    }
}

void Task::reset(){
    remainingTime = executionTime;
    completionTime = 0;
    turnaroundTime = 0;
    waitingTime = 0;
    suspensionTime = 0;
    suspensionCount = 0;
    emergencyPreemptionCount = 0;
    deadlineMissed = false;
    adaptiveWaitingTime = 0;
    state = TaskState::CREATED;
}

void Task::addSuspensionTime(unsigned long time){
    suspensionTime += time;
}

void Task::incrementSuspensionCount(){
    suspensionCount++;
}

void Task::incrementEmergencyPreemptionCount(){
    emergencyPreemptionCount++;
}

bool Task::isDeadlineMissed(unsigned long currentTime) const{
    return currentTime > deadline && state != TaskState::COMPLETED;
}

long Task::getDeadlineSlack(unsigned long currentTime) const
{
    return static_cast<long>(deadline) - static_cast<long>(currentTime) - static_cast<long>(remainingTime);
}
bool Task::isDeadlineMissed() const{
    return deadlineMissed;
}

void Task::setDeadlineMissed(bool missed){
    deadlineMissed = missed;
}

unsigned long Task::getAdaptiveWaitingTime() const
{
    return adaptiveWaitingTime;
}

void Task::incrementAdaptiveWaitingTime()
{
    adaptiveWaitingTime++;
}

void Task::resetAdaptiveWaitingTime()
{
    adaptiveWaitingTime = 0;
}