#ifndef TASK_H     // Is TASK_H NOT defined?
#define TASK_H     // If yes, define it

#include <string>

// Represents the current state of a task during its lifecycle.
enum class TaskState{
    CREATED,
    READY,
    RUNNING,
    WAITING,
    COMPLETED,
    SUSPENDED
};

// Represents a single task managed by our scheduler.
class Task{
private:
    // Unique identifier for the task.
    int id;
    // Human-readable name of the task.
    std::string name;

    // Priority assigned to the task.
    // Lower value = higher priority.(Priority Scheduling)
    int priority;

    // Time at which the task enters the system.(FCFS)
    unsigned long arrivalTime;

    // Amount of processor time required by the task.(Round Robin)
    unsigned long executionTime;

    // Maximum time by which the task should ideally finish.(Adaptive scheduling)
    unsigned long deadline;

    // Current state of the task.
    TaskState state;

    unsigned long completionTime=0;

    unsigned long turnaroundTime=0;
    
    unsigned long waitingTime=0;

    // Amount of execution time still required by the task.
    // Used by Round Robin scheduling.
    unsigned long remainingTime;

    unsigned long suspensionTime = 0;
    
    int suspensionCount = 0;
    
    int emergencyPreemptionCount = 0;

    bool deadlineMissed = false;

    unsigned long adaptiveWaitingTime = 0;

public:

    // Constructor used to create and initialize a task.
    Task(int id,
         std::string name,
         int priority,
         unsigned long arrivalTime,
         unsigned long executionTime,
         unsigned long deadline);
    
    // Getter functions allow the scheduler to read task information.
    int getId() const;
    std::string getName() const;
    int getPriority() const;
    unsigned long getArrivalTime() const;
    unsigned long getExecutionTime() const;
    unsigned long getDeadline() const;
    unsigned long getCompletionTime() const;
    unsigned long getTurnaroundTime() const;
    unsigned long getWaitingTime() const;
    unsigned long getRemainingTime() const;
    unsigned long getSuspensionTime() const;
    int getSuspensionCount() const;
    int getEmergencyPreemptionCount() const;
    bool isDeadlineMissed(unsigned long currentTime) const;
    long getDeadlineSlack(unsigned long currentTime) const;
    bool isDeadlineMissed() const;
    TaskState getState() const;

    // Setter functions allow selected task properties to be modified.
    void setPriority(int priority);
    void setState(TaskState state);
    void setCompletionTime(unsigned long completionTime);
    void setTurnaroundTime(unsigned long turnaroundTime);
    void setWaitingTime(unsigned long waitingTime);
    void setDeadlineMissed(bool missed);

    // Reduces the remaining execution time after a time slice.
    void reduceRemainingTime(unsigned long time);
    void reset();
    void addSuspensionTime(unsigned long time);
    void incrementSuspensionCount();
    void incrementEmergencyPreemptionCount();

    unsigned long getAdaptiveWaitingTime() const;
    void incrementAdaptiveWaitingTime();
    void resetAdaptiveWaitingTime();
};

#endif       // End of the protection