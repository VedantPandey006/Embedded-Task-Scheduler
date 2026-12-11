//scheduler.h
#ifndef EMBEDDED_TASK_SCHEDULER_SCHEDULER_H
#define EMBEDDED_TASK_SCHEDULER_SCHEDULER_H

#include "task.h"
#include "queue.h"
#include "priority_queue.h"
#include "circular_queue.h"

static const int MAX_TASKS = 10;

struct SchedulerResult{
    float averageWaitingTime;
    float averageTurnaroundTime;
};
enum class SchedulingMode
{
    FCFS,
    PRIORITY,
    ROUND_ROBIN,
    ADAPTIVE
};

// Scheduler stores the tasks and runs different scheduling algorithms
// using the appropriate data structure for each algorithm.
class Scheduler{
private:
    // Master list of tasks.
    // The tasks remain available even after one scheduling algorithm runs.
    Task* tasks[MAX_TASKS];
    int taskCount;
    bool isEmergency(Task* task);
    Task* findEmergencyTask(unsigned long currentTime);
    void executeEmergencyTask(Task* emergencyTask, unsigned long& currentTime);
    void suspendForEmergency(Task* runningTask);
    int calculateEffectivePriority(Task* task, unsigned long currentTime);
    void updateAdaptiveWaitingTime(Task* runningTask);
    Task* selectAdaptiveTask(unsigned long currentTime);
    // Live scheduling state
    bool liveModeActive = false;
    SchedulingMode liveMode = SchedulingMode::FCFS;
    unsigned long liveCurrentTime = 0;
    unsigned long liveTimeQuantum = 2;

    Task* liveRunningTask = nullptr;
    unsigned long liveExecutedInQuantum = 0;
    bool liveTaskWasRunning = false;
    Task* liveExecutedTask = nullptr;

    int liveRoundRobinNextIndex = 0;

public:
    Scheduler();

    bool addTask(Task* task);

    void runFCFS();
    void runPriority();
    void runRoundRobin(unsigned long timeQuantum);

    void compareAll();

    void runAdaptive();
    void suspendForAdaptivePreemption(Task* runningTask);

    // Live scheduler interface
    void startLive(SchedulingMode mode);
    void updateLive();
    void stopLive();
    bool isLiveActive() const;
    Task* consumeExecutedTask();
    unsigned long getLiveCurrentTime() const;
};

#endif // EMBEDDED_TASK_SCHEDULER_SCHEDULER_Hs