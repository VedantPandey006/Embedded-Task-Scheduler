//scheduler.cpp
#include <Arduino.h>
#include "scheduler.h"
#include <climits>

Scheduler::Scheduler(){
    taskCount = 0;
}
bool Scheduler::isEmergency(Task* task){
    return task != nullptr && task->getPriority() == 0;
}

Task* Scheduler::findEmergencyTask(unsigned long currentTime){
    for (int i = 0; i < taskCount; i++){
        if (isEmergency(tasks[i]) && tasks[i]->getState() != TaskState::COMPLETED && tasks[i]->getArrivalTime() <= currentTime){
            return tasks[i];
        }
    }
    return nullptr;
}

void Scheduler::executeEmergencyTask(Task* emergencyTask,unsigned long& currentTime){
    if (emergencyTask == nullptr)
        return;

    emergencyTask->setState(TaskState::RUNNING);

    Serial.println();
    Serial.println("!!! EMERGENCY TASK DETECTED !!!");
    Serial.print("Emergency Task: ");
    Serial.println(emergencyTask->getName().c_str());

    // Emergency task executes completely.
    while (emergencyTask->getRemainingTime() > 0){
        currentTime++;

        emergencyTask->reduceRemainingTime(1);

        Serial.print("Emergency Task Running: ");
        Serial.print(emergencyTask->getName().c_str());
        Serial.print(" | Time: ");
        Serial.println(currentTime);
    }

    emergencyTask->setCompletionTime(currentTime);

    unsigned long turnaroundTime = emergencyTask->getCompletionTime() - emergencyTask->getArrivalTime();

    emergencyTask->setTurnaroundTime(turnaroundTime);

    unsigned long waitingTime = emergencyTask->getTurnaroundTime() - emergencyTask->getExecutionTime();

    emergencyTask->setWaitingTime(waitingTime);

    emergencyTask->setState(TaskState::COMPLETED);

    Serial.print("Emergency Completed: ");
    Serial.println(emergencyTask->getName().c_str());
}

bool Scheduler::addTask(Task* task){
    if (task == nullptr || taskCount >= MAX_TASKS){
        return false;
    }
    // Store the task in the master list.
    tasks[taskCount] = task;
    taskCount++;

    // A newly added task is ready to be scheduled.
    task->setState(TaskState::READY);

    return true;
}

void Scheduler::suspendForEmergency(Task* runningTask){
    if (runningTask == nullptr)
        return;

    runningTask->setState(TaskState::SUSPENDED);

    runningTask->incrementEmergencyPreemptionCount();

    Serial.println();
    Serial.print("Task Suspended by Emergency: ");
    Serial.println(runningTask->getName().c_str());

    Serial.print("Remaining Time: ");
    Serial.println(runningTask->getRemainingTime());

    Serial.print("Emergency Preemptions: ");
    Serial.println(runningTask->getEmergencyPreemptionCount());
}


void Scheduler::runFCFS()
{
    Serial.println();
    Serial.println("===== FCFS SCHEDULER =====");

    Queue fcfsQueue;

    unsigned long currentTime = 0;
    int completedTasks = 0;
    bool added[MAX_TASKS] = {false};

    while (completedTasks < taskCount)
    {
        // Check for an emergency before selecting a normal task.
        Task* emergencyTask = findEmergencyTask(currentTime);

        if (emergencyTask != nullptr)
        {
            executeEmergencyTask(emergencyTask, currentTime);
            completedTasks++;
            continue;
        }

        // Add arrived normal tasks to the FCFS queue.
        for (int i = 0; i < taskCount; i++)
        {
            if (!added[i] &&
                !isEmergency(tasks[i]) &&
                tasks[i]->getState() != TaskState::COMPLETED &&
                tasks[i]->getArrivalTime() <= currentTime)
            {
                if (fcfsQueue.enqueue(tasks[i]))
                {
                    added[i] = true;
                }
                else
                {
                    Serial.print("Queue Full. Could not add task: ");
                    Serial.println(tasks[i]->getName().c_str());
                }
            }
        }

        // If no normal task is ready, move to the next arrival.
        if (fcfsQueue.isEmpty())
        {
            unsigned long nextArrival = 0;
            bool found = false;

            for (int i = 0; i < taskCount; i++)
            {
                Task* candidate = tasks[i];

                if (candidate == nullptr ||
                    candidate->getState() == TaskState::COMPLETED)
                {
                    continue;
                }

                if (candidate->getArrivalTime() > currentTime)
                {
                    if (!found || candidate->getArrivalTime() < nextArrival)
                    {
                        nextArrival = candidate->getArrivalTime();
                        found = true;
                    }
                }
            }

            if (found)
            {
                currentTime = nextArrival;
                continue;
            }

            break;
        }

        Task* task = fcfsQueue.dequeue();

        if (task == nullptr)
        {
            break;
        }

        task->setState(TaskState::RUNNING);

        Serial.println();
        Serial.print("Task: ");
        Serial.println(task->getName().c_str());

        Serial.print("Arrival Time: ");
        Serial.println(task->getArrivalTime());

        Serial.print("Execution Time: ");
        Serial.println(task->getExecutionTime());

        // Execute the task one time unit at a time.
        // If an emergency interrupts it, resume THIS task afterward.
        while (task->getRemainingTime() > 0)
        {
            currentTime++;
            task->reduceRemainingTime(1);

            Serial.print("Running: ");
            Serial.print(task->getName().c_str());
            Serial.print(" | Time: ");
            Serial.println(currentTime);

            // If the task has completed, do not interrupt it.
            // The outer loop checks for emergencies before the next task.
            if (task->getRemainingTime() == 0)
            {
                break;
            }

            // Check for an emergency after each execution unit.
            emergencyTask = findEmergencyTask(currentTime);

            if (emergencyTask != nullptr)
            {
                unsigned long suspensionStartTime = currentTime;

                // Suspend the normal task.
                suspendForEmergency(task);

                // Execute the emergency task completely.
                executeEmergencyTask(emergencyTask, currentTime);
                completedTasks++;

                // Calculate the time spent handling the emergency.
                unsigned long suspensionDuration =
                    currentTime - suspensionStartTime;

                task->addSuspensionTime(suspensionDuration);

                Serial.print("Suspension Time Added: ");
                Serial.println(suspensionDuration);

                Serial.print("Total Suspension Time: ");
                Serial.println(task->getSuspensionTime());

                // Resume the interrupted task immediately.
                task->setState(TaskState::RUNNING);

                Serial.print("Resuming interrupted task: ");
                Serial.println(task->getName().c_str());

                // IMPORTANT:
                // Do not enqueue the interrupted task.
                // Continue this same while loop to resume it.
            }
        }

        // Calculate metrics after the normal task finishes.
        task->setCompletionTime(currentTime);

        unsigned long turnaroundTime =
            task->getCompletionTime() - task->getArrivalTime();

        task->setTurnaroundTime(turnaroundTime);

        unsigned long waitingTime =
            task->getTurnaroundTime()
            - task->getExecutionTime()
            - task->getSuspensionTime();

        task->setWaitingTime(waitingTime);

        // Check whether the deadline was missed.
        if (task->getCompletionTime() > task->getDeadline())
        {
            task->setDeadlineMissed(true);

            Serial.print("DEADLINE MISSED: ");
            Serial.println(task->getName().c_str());
        }
        else
        {
            task->setDeadlineMissed(false);

            Serial.print("Deadline Met: ");
            Serial.println(task->getName().c_str());
        }

        task->setState(TaskState::COMPLETED);

        Serial.print("Completed: ");
        Serial.println(task->getName().c_str());

        Serial.print("Completion Time: ");
        Serial.println(task->getCompletionTime());

        Serial.print("Turnaround Time: ");
        Serial.println(task->getTurnaroundTime());

        Serial.print("Waiting Time: ");
        Serial.println(task->getWaitingTime());

        Serial.println();

        completedTasks++;
    }
}



void Scheduler::runPriority()
{
    Serial.println();
    Serial.println("===== PRIORITY SCHEDULER =====");

    PriorityQueue priorityQueue;

    unsigned long currentTime = 0;
    int completedTasks = 0;
    bool added[MAX_TASKS] = {false};

    while (completedTasks < taskCount)
    {
        // Add arrived NORMAL tasks to the priority queue.
        for (int i = 0; i < taskCount; i++)
        {
            if (!added[i] &&
                !isEmergency(tasks[i]) &&
                tasks[i]->getState() != TaskState::COMPLETED &&
                tasks[i]->getArrivalTime() <= currentTime)
            {
                if (priorityQueue.enqueue(tasks[i]))
                {
                    added[i] = true;
                }
                else
                {
                    Serial.print("Queue Full. Could not add task: ");
                    Serial.println(tasks[i]->getName().c_str());
                }
            }
        }

        // Emergency task always gets highest precedence.
        Task* emergencyTask = findEmergencyTask(currentTime);

        if (emergencyTask != nullptr)
        {
            executeEmergencyTask(emergencyTask, currentTime);
            completedTasks++;
            continue;
        }

        // If no normal task is ready, find the next arrival.
        if (priorityQueue.isEmpty())
        {
            unsigned long nextArrival = 0;
            bool found = false;

            for (int i = 0; i < taskCount; i++)
            {
                Task* candidate = tasks[i];

                if (candidate == nullptr ||
                    candidate->getState() == TaskState::COMPLETED)
                {
                    continue;
                }

                if (candidate->getArrivalTime() > currentTime)
                {
                    if (!found ||
                        candidate->getArrivalTime() < nextArrival)
                    {
                        nextArrival = candidate->getArrivalTime();
                        found = true;
                    }
                }
            }

            if (found)
            {
                currentTime = nextArrival;
                continue;
            }

            break;
        }

        Task* task = priorityQueue.dequeue();

        if (task == nullptr)
        {
            break;
        }

        task->setState(TaskState::RUNNING);

        Serial.println();
        Serial.print("Task: ");
        Serial.println(task->getName().c_str());

        Serial.print("Arrival Time: ");
        Serial.println(task->getArrivalTime());

        Serial.print("Priority: ");
        Serial.println(task->getPriority());

        Serial.print("Execution Time: ");
        Serial.println(task->getExecutionTime());

        // Execute one unit at a time to detect emergencies.
        // After an emergency, this same task resumes immediately.
        while (task->getRemainingTime() > 0)
        {
            currentTime++;
            task->reduceRemainingTime(1);

            Serial.print("Running: ");
            Serial.print(task->getName().c_str());
            Serial.print(" | Time: ");
            Serial.println(currentTime);

            // Do not interrupt a task that has just completed.
            if (task->getRemainingTime() == 0)
            {
                break;
            }

            // Check for an emergency after each execution unit.
            emergencyTask = findEmergencyTask(currentTime);

            if (emergencyTask != nullptr)
            {
                unsigned long suspensionStartTime = currentTime;

                // Suspend the currently running normal task.
                suspendForEmergency(task);

                // Execute the emergency task completely.
                executeEmergencyTask(emergencyTask, currentTime);
                completedTasks++;

                // Calculate suspension duration.
                unsigned long suspensionDuration =
                    currentTime - suspensionStartTime;

                task->addSuspensionTime(suspensionDuration);

                Serial.print("Suspension Time Added: ");
                Serial.println(suspensionDuration);

                Serial.print("Total Suspension Time: ");
                Serial.println(task->getSuspensionTime());

                // Resume the interrupted task immediately.
                task->setState(TaskState::RUNNING);

                Serial.print("Resuming interrupted task: ");
                Serial.println(task->getName().c_str());

                // No break and no re-enqueue:
                // continue executing this task's remaining time.
            }
        }

        // Calculate metrics only after the task finishes.
        task->setCompletionTime(currentTime);

        unsigned long turnaroundTime =
            task->getCompletionTime() -
            task->getArrivalTime();

        task->setTurnaroundTime(turnaroundTime);

        unsigned long waitingTime =
            task->getTurnaroundTime() -
            task->getExecutionTime() -
            task->getSuspensionTime();

        task->setWaitingTime(waitingTime);

        // Check whether the task missed its deadline.
        if (task->getCompletionTime() > task->getDeadline())
        {
            task->setDeadlineMissed(true);

            Serial.print("DEADLINE MISSED: ");
            Serial.println(task->getName().c_str());
        }
        else
        {
            task->setDeadlineMissed(false);

            Serial.print("Deadline Met: ");
            Serial.println(task->getName().c_str());
        }

        task->setState(TaskState::COMPLETED);

        Serial.print("Completed: ");
        Serial.println(task->getName().c_str());

        Serial.print("Completion Time: ");
        Serial.println(task->getCompletionTime());

        Serial.print("Turnaround Time: ");
        Serial.println(task->getTurnaroundTime());

        Serial.print("Waiting Time: ");
        Serial.println(task->getWaitingTime());

        Serial.println();

        completedTasks++;
    }
}


void Scheduler::runRoundRobin(unsigned long timeQuantum)
{
    Serial.println();
    Serial.println("===== ROUND ROBIN SCHEDULER =====");

    if (timeQuantum == 0)
    {
        Serial.println("Invalid time quantum.");
        return;
    }

    CircularQueue roundRobinQueue;

    unsigned long currentTime = 0;
    int completedTasks = 0;
    bool added[MAX_TASKS] = {false};

    while (completedTasks < taskCount)
    {
        // Add arrived NORMAL tasks to the Round Robin queue.
        for (int i = 0; i < taskCount; i++)
        {
            if (!added[i] &&
                !isEmergency(tasks[i]) &&
                tasks[i]->getState() != TaskState::COMPLETED &&
                tasks[i]->getArrivalTime() <= currentTime)
            {
                if (roundRobinQueue.enqueue(tasks[i]))
                {
                    added[i] = true;
                }
                else
                {
                    Serial.print("Queue Full. Could not add task: ");
                    Serial.println(tasks[i]->getName().c_str());
                }
            }
        }

        // Emergency tasks always get highest precedence.
        Task* emergencyTask = findEmergencyTask(currentTime);

        if (emergencyTask != nullptr)
        {
            executeEmergencyTask(emergencyTask, currentTime);
            completedTasks++;
            continue;
        }

        // If no normal task is ready, move to the next arrival.
        if (roundRobinQueue.isEmpty())
        {
            unsigned long nextArrival = 0;
            bool found = false;

            for (int i = 0; i < taskCount; i++)
            {
                Task* candidate = tasks[i];

                if (candidate == nullptr ||
                    candidate->getState() == TaskState::COMPLETED)
                {
                    continue;
                }

                if (candidate->getArrivalTime() > currentTime)
                {
                    if (!found ||
                        candidate->getArrivalTime() < nextArrival)
                    {
                        nextArrival = candidate->getArrivalTime();
                        found = true;
                    }
                }
            }

            if (found)
            {
                currentTime = nextArrival;
                continue;
            }

            break;
        }

        Task* task = roundRobinQueue.dequeue();

        if (task == nullptr)
        {
            break;
        }

        task->setState(TaskState::RUNNING);

        Serial.println();
        Serial.print("Task: ");
        Serial.println(task->getName().c_str());

        Serial.print("Remaining Time Before: ");
        Serial.println(task->getRemainingTime());

        unsigned long executedTime = 0;

        // Execute up to one time quantum.
        // Emergency interruptions do not consume the normal task's quantum.
        while (executedTime < timeQuantum &&
               task->getRemainingTime() > 0)
        {
            currentTime++;
            executedTime++;

            task->reduceRemainingTime(1);

            Serial.print("Running: ");
            Serial.print(task->getName().c_str());
            Serial.print(" | Time: ");
            Serial.println(currentTime);

            // If the task has completed, do not interrupt it.
            if (task->getRemainingTime() == 0)
            {
                break;
            }

            // Register newly arrived normal tasks.
            for (int i = 0; i < taskCount; i++)
            {
                if (!added[i] &&
                    !isEmergency(tasks[i]) &&
                    tasks[i]->getState() != TaskState::COMPLETED &&
                    tasks[i]->getArrivalTime() <= currentTime)
                {
                    if (roundRobinQueue.enqueue(tasks[i]))
                    {
                        added[i] = true;
                    }
                    else
                    {
                        Serial.print("Queue Full. Could not add task: ");
                        Serial.println(tasks[i]->getName().c_str());
                    }
                }
            }

            // Check for an emergency after each execution unit.
            emergencyTask = findEmergencyTask(currentTime);

            if (emergencyTask != nullptr)
            {
                unsigned long suspensionStartTime = currentTime;

                // Suspend the currently running task.
                suspendForEmergency(task);

                // Execute the emergency task completely.
                executeEmergencyTask(emergencyTask, currentTime);
                completedTasks++;

                // Calculate suspension duration.
                unsigned long suspensionDuration =
                    currentTime - suspensionStartTime;

                task->addSuspensionTime(suspensionDuration);

                Serial.print("Suspension Time Added: ");
                Serial.println(suspensionDuration);

                Serial.print("Total Suspension Time: ");
                Serial.println(task->getSuspensionTime());

                // Resume the interrupted task immediately.
                task->setState(TaskState::RUNNING);

                Serial.print("Resuming interrupted task: ");
                Serial.println(task->getName().c_str());

                // No break and no re-enqueue here.
                // The same task continues with its remaining quantum.
            }
        }

        Serial.print("Executed For: ");
        Serial.println(executedTime);

        Serial.print("Remaining Time After: ");
        Serial.println(task->getRemainingTime());

        // Task completed.
        if (task->getRemainingTime() == 0)
        {
            task->setCompletionTime(currentTime);

            unsigned long turnaroundTime =
                task->getCompletionTime() -
                task->getArrivalTime();

            task->setTurnaroundTime(turnaroundTime);

            unsigned long waitingTime =
                task->getTurnaroundTime() -
                task->getExecutionTime() -
                task->getSuspensionTime();

            task->setWaitingTime(waitingTime);

            // Check whether the task missed its deadline.
            if (task->getCompletionTime() > task->getDeadline())
            {
                task->setDeadlineMissed(true);

                Serial.print("DEADLINE MISSED: ");
                Serial.println(task->getName().c_str());
            }
            else
            {
                task->setDeadlineMissed(false);

                Serial.print("Deadline Met: ");
                Serial.println(task->getName().c_str());
            }

            task->setState(TaskState::COMPLETED);

            Serial.print("Completed: ");
            Serial.println(task->getName().c_str());

            Serial.print("Completion Time: ");
            Serial.println(task->getCompletionTime());

            Serial.print("Turnaround Time: ");
            Serial.println(task->getTurnaroundTime());

            Serial.print("Waiting Time: ");
            Serial.println(task->getWaitingTime());

            completedTasks++;
        }
        else
        {
            // The normal time quantum expired.
            // Now return the task to the end of the RR queue.
            task->setState(TaskState::READY);

            if (roundRobinQueue.enqueue(task))
            {
                Serial.println(
                    "Time quantum expired. Task moved to queue end.");
            }
            else
            {
                Serial.print("Queue Full. Could not re-add task: ");
                Serial.println(task->getName().c_str());
            }
        }

        Serial.println();
    }
}

void Scheduler::compareAll(){
    Serial.println();
    Serial.println("===== SCHEDULER COMPARISON =====");
    if (taskCount == 0){
        Serial.println("No tasks available for comparison.");
        return;
    }
    // ---------------- FCFS ----------------
    for (int i = 0; i < taskCount; i++)
        tasks[i]->reset();

    runFCFS();
    float fcfsWaiting = 0;
    float fcfsTurnaround = 0;
    for (int i = 0; i < taskCount; i++){
        fcfsWaiting += tasks[i]->getWaitingTime();
        fcfsTurnaround += tasks[i]->getTurnaroundTime();
    }
    fcfsWaiting /= taskCount;
    fcfsTurnaround /= taskCount;
    // ---------------- PRIORITY ----------------
    for (int i = 0; i < taskCount; i++)
        tasks[i]->reset();

    runPriority();
    float priorityWaiting = 0;
    float priorityTurnaround = 0;
    for (int i = 0; i < taskCount; i++){
        priorityWaiting += tasks[i]->getWaitingTime();
        priorityTurnaround += tasks[i]->getTurnaroundTime();
    }
    priorityWaiting /= taskCount;
    priorityTurnaround /= taskCount;
    // ---------------- ROUND ROBIN ----------------
    for (int i = 0; i < taskCount; i++)
        tasks[i]->reset();

    runRoundRobin(2);
    float rrWaiting = 0;
    float rrTurnaround = 0;
    for (int i = 0; i < taskCount; i++){
        rrWaiting += tasks[i]->getWaitingTime();
        rrTurnaround += tasks[i]->getTurnaroundTime();
    }
    rrWaiting /= taskCount;
    rrTurnaround /= taskCount;
    // ---------------- RESET ----------------
    for (int i = 0; i < taskCount; i++)
        tasks[i]->reset();

    // ---------------- COMPARISON TABLE ----------------
    Serial.println();
    Serial.println("Algorithm       Avg WT       Avg TAT");
    Serial.println("------------------------------------");

    Serial.print("FCFS            ");
    Serial.print(fcfsWaiting);
    Serial.print("          ");
    Serial.println(fcfsTurnaround);

    Serial.print("Priority        ");
    Serial.print(priorityWaiting);
    Serial.print("          ");
    Serial.println(priorityTurnaround);

    Serial.print("Round Robin     ");
    Serial.print(rrWaiting);
    Serial.print("          ");
    Serial.println(rrTurnaround);

    Serial.println("------------------------------------");
}

int Scheduler::calculateEffectivePriority(Task* task,
                                          unsigned long currentTime)
{
    if (task == nullptr)
        return INT_MAX;

    // Original priority is never modified.
    int originalPriority = task->getPriority();

    // Slack considers deadline, current time,
    // and remaining execution time.
    long deadlineSlack =
        task->getDeadlineSlack(currentTime);

    // --------------------------------------------------
    // Deadline-based boost
    // --------------------------------------------------
    int deadlineBoost = 0;

    if (deadlineSlack < 0)
    {
        // Deadline has already been missed.
        deadlineBoost = 2;
    }
    else if (deadlineSlack <= 1)
    {
        deadlineBoost = 2;
    }
    else if (deadlineSlack <= 4)
    {
        deadlineBoost = 1;
    }

    // --------------------------------------------------
    // Waiting-time aging boost
    // --------------------------------------------------
    unsigned long waitingTime =
        task->getAdaptiveWaitingTime();

    int waitingBoost = 0;

    if (waitingTime >= 10)
    {
        waitingBoost = 2;
    }
    else if (waitingTime >= 5)
    {
        waitingBoost = 1;
    }

    // --------------------------------------------------
    // Weighted adaptive boost
    // --------------------------------------------------
    float adaptiveBoost =
        (0.7f * deadlineBoost) +
        (0.3f * waitingBoost);

    int effectivePriority =
        static_cast<int>(
            originalPriority - adaptiveBoost
        );

    // Priority 0 is reserved for emergency tasks.
    if (effectivePriority < 1)
        effectivePriority = 1;

    return effectivePriority;
}

Task* Scheduler::selectAdaptiveTask(unsigned long currentTime)
{
    Task* selectedTask = nullptr;
    int bestEffectivePriority = INT_MAX;

    for (int i = 0; i < taskCount; i++)
    {
        Task* task = tasks[i];

        // Ignore invalid, emergency, completed,
        // and not-yet-arrived tasks.
        if (task == nullptr ||
            isEmergency(task) ||
            task->getState() == TaskState::COMPLETED ||
            task->getArrivalTime() > currentTime)
        {
            continue;
        }

        int effectivePriority =
            calculateEffectivePriority(task, currentTime);

        if (selectedTask == nullptr ||
            effectivePriority < bestEffectivePriority)
        {
            selectedTask = task;
            bestEffectivePriority = effectivePriority;
        }
    }

    return selectedTask;
}
void Scheduler::runAdaptive()
{
    Serial.println();
    Serial.println("===== ADAPTIVE SCHEDULER =====");

    unsigned long currentTime = 0;
    int completedTasks = 0;

    while (completedTasks < taskCount)
    {
        // --------------------------------------------------
        // 1. Emergency tasks always have highest precedence.
        // --------------------------------------------------
        Task* emergencyTask = findEmergencyTask(currentTime);

        if (emergencyTask != nullptr)
        {
            executeEmergencyTask(
                emergencyTask,
                currentTime
            );

            completedTasks++;

            continue;
        }

        // --------------------------------------------------
        // 2. Select the best normal task dynamically.
        // --------------------------------------------------
        Task* task = selectAdaptiveTask(currentTime);

        // --------------------------------------------------
        // 3. CPU idle: move to earliest future arrival.
        //    Emergency arrivals are also considered.
        // --------------------------------------------------
        if (task == nullptr)
        {
            unsigned long nextArrival = 0;
            bool found = false;

            for (int i = 0; i < taskCount; i++)
            {
                Task* candidate = tasks[i];

                if (candidate == nullptr ||
                    candidate->getState() == TaskState::COMPLETED)
                {
                    continue;
                }

                if (candidate->getArrivalTime() > currentTime)
                {
                    if (!found ||
                        candidate->getArrivalTime() < nextArrival)
                    {
                        nextArrival =
                            candidate->getArrivalTime();

                        found = true;
                    }
                }
            }

            if (found)
            {
                currentTime = nextArrival;
                continue;
            }

            break;
        }

        // --------------------------------------------------
        // 4. Calculate current adaptive values.
        // --------------------------------------------------
        int effectivePriority =
            calculateEffectivePriority(
                task,
                currentTime
            );

        long deadlineSlack =
            task->getDeadlineSlack(currentTime);

        Serial.println();

        Serial.print("Task Selected: ");
        Serial.println(task->getName().c_str());

        Serial.print("Base Priority: ");
        Serial.println(task->getPriority());

        Serial.print("Effective Priority: ");
        Serial.println(effectivePriority);

        Serial.print("Deadline Slack: ");
        Serial.println(deadlineSlack);

        Serial.print("Waiting Time: ");
        Serial.println(
            task->getAdaptiveWaitingTime()
        );

        // --------------------------------------------------
        // Task is now getting CPU.
        // Adaptive waiting period resets.
        // --------------------------------------------------
        task->resetAdaptiveWaitingTime();
        task->setState(TaskState::RUNNING);

        // --------------------------------------------------
        // 5. Execute one time unit at a time.
        // --------------------------------------------------
        while (task->getRemainingTime() > 0)
        {
            currentTime++;

            task->reduceRemainingTime(1);

            Serial.print("Running: ");
            Serial.print(task->getName().c_str());
            Serial.print(" | Time: ");
            Serial.println(currentTime);

            // --------------------------------------------------
            // Update waiting time of other READY tasks.
            // --------------------------------------------------
            updateAdaptiveWaitingTime(task);

            // --------------------------------------------------
            // First check whether the current task has completed.
            // A completed task must not be preempted.
            // --------------------------------------------------
            if (task->getRemainingTime() == 0)
            {
                task->setCompletionTime(currentTime);

                unsigned long turnaroundTime =
                    task->getCompletionTime() -
                    task->getArrivalTime();

                task->setTurnaroundTime(
                    turnaroundTime
                );

                unsigned long waitingTime =
                    task->getTurnaroundTime() -
                    task->getExecutionTime() -
                    task->getSuspensionTime();

                task->setWaitingTime(
                    waitingTime
                );

                // --------------------------------------------------
                // Deadline check.
                // --------------------------------------------------
                if (task->getCompletionTime() >
                    task->getDeadline())
                {
                    task->setDeadlineMissed(true);

                    Serial.print(
                        "DEADLINE MISSED: "
                    );

                    Serial.println(
                        task->getName().c_str()
                    );
                }
                else
                {
                    task->setDeadlineMissed(false);

                    Serial.print(
                        "Deadline Met: "
                    );

                    Serial.println(
                        task->getName().c_str()
                    );
                }

                task->setState(
                    TaskState::COMPLETED
                );

                Serial.print("Completed: ");
                Serial.println(
                    task->getName().c_str()
                );

                Serial.print("Completion Time: ");
                Serial.println(
                    task->getCompletionTime()
                );

                Serial.print("Turnaround Time: ");
                Serial.println(
                    task->getTurnaroundTime()
                );

                Serial.print("Waiting Time: ");
                Serial.println(
                    task->getWaitingTime()
                );

                completedTasks++;

                break;
            }

            // --------------------------------------------------
            // Emergency check.
            // --------------------------------------------------
            emergencyTask =
                findEmergencyTask(currentTime);

            if (emergencyTask != nullptr)
            {
                unsigned long suspensionStartTime =
                    currentTime;

                suspendForEmergency(task);

                executeEmergencyTask(
                    emergencyTask,
                    currentTime
                );

                unsigned long suspensionDuration =
                    currentTime -
                    suspensionStartTime;

                task->addSuspensionTime(
                    suspensionDuration
                );

                task->setState(
                    TaskState::READY
                );

                Serial.print(
                    "Suspension Time Added: "
                );

                Serial.println(
                    suspensionDuration
                );

                break;
            }

            // --------------------------------------------------
            // Adaptive preemption check.
            // --------------------------------------------------
            Task* nextTask =
                selectAdaptiveTask(currentTime);

            if (nextTask != nullptr &&
                nextTask != task)
            {
                long waitingSlack =
                    nextTask->getDeadlineSlack(
                        currentTime
                    );

                long runningRemaining =
                    static_cast<long>(
                        task->getRemainingTime()
                    );

                int waitingEP =
                    calculateEffectivePriority(
                        nextTask,
                        currentTime
                    );

                int runningEP =
                    calculateEffectivePriority(
                        task,
                        currentTime
                    );

                // --------------------------------------------------
                // Normal adaptive preemption rule:
                //
                // Slack(waiting) < Remaining(running)
                // AND
                // EP(waiting) < EP(running)
                // --------------------------------------------------
                if (waitingSlack < runningRemaining &&
                    waitingEP < runningEP)
                {
                    suspendForAdaptivePreemption(
                        task
                    );

                    task->incrementSuspensionCount();

                    task->setState(
                        TaskState::READY
                    );

                    Serial.println();

                    Serial.print(
                        "Adaptive Preemption: "
                    );

                    Serial.println(
                        task->getName().c_str()
                    );

                    Serial.print(
                        "Preempted By: "
                    );

                    Serial.println(
                        nextTask->getName().c_str()
                    );

                    break;
                }
            }

            // --------------------------------------------------
            // Recalculate effective priority for the
            // next scheduling decision.
            // --------------------------------------------------
            effectivePriority =
                calculateEffectivePriority(
                    task,
                    currentTime
                );
        }

        // --------------------------------------------------
        // If task was preempted or suspended,
        // select again.
        //
        // If task completed, completedTasks was already
        // incremented inside the completion block.
        // --------------------------------------------------
        if (task->getRemainingTime() > 0)
        {
            continue;
        }
    }
}

void Scheduler::updateAdaptiveWaitingTime(Task* runningTask)
{
    for (int i = 0; i < taskCount; i++)
    {
        Task* task = tasks[i];

        if (task == nullptr ||
            task == runningTask ||
            isEmergency(task) ||
            task->getState() == TaskState::COMPLETED)
        {
            continue;
        }

        // Only tasks that are READY are considered waiting.
        if (task->getState() == TaskState::READY)
        {
            task->incrementAdaptiveWaitingTime();
        }
    }
}

void Scheduler::suspendForAdaptivePreemption(
    Task* runningTask)
{
    if (runningTask == nullptr)
        return;

    runningTask->setState(TaskState::SUSPENDED);

    Serial.println();
    Serial.print("Task Suspended by Adaptive Preemption: ");
    Serial.println(
        runningTask->getName().c_str()
    );

    Serial.print("Remaining Time: ");
    Serial.println(
        runningTask->getRemainingTime()
    );

    Serial.print("Suspension Count: ");
    Serial.println(
        runningTask->getSuspensionCount()
    );
}

// ==========================================================
// LIVE SCHEDULER
// Executes one time unit per updateLive() call.
// ==========================================================

void Scheduler::startLive(SchedulingMode mode)
{
    liveMode = mode;
    liveModeActive = true;

    liveCurrentTime = 0;
    liveExecutedInQuantum = 0;
    liveRunningTask = nullptr;
    liveTaskWasRunning = false;
    liveRoundRobinNextIndex = 0;

    // Reset predefined tasks.
    // Event-triggered tasks use IDs 4 and above.
    // They must remain dormant until their events occur.

    for (int i = 0; i < taskCount; i++)
    {
        if (tasks[i] == nullptr)
            continue;

        tasks[i]->reset();

        if (tasks[i]->getId() <= 3)
        {
            // Predefined tasks execute when a scheduling mode starts.
            tasks[i]->setState(TaskState::READY);
        }
        else
        {
            // Event-driven tasks must not execute automatically
            // when a scheduling mode starts or restarts.
            tasks[i]->setState(TaskState::COMPLETED);
        }
    }

    Serial.println();
    Serial.println("===== LIVE SCHEDULER STARTED =====");

    Serial.print("Algorithm: ");

    switch (liveMode)
    {
        case SchedulingMode::FCFS:
            Serial.println("FCFS");
            break;

        case SchedulingMode::PRIORITY:
            Serial.println("Priority Scheduling");
            break;

        case SchedulingMode::ROUND_ROBIN:
            Serial.println("Round Robin");
            break;

        case SchedulingMode::ADAPTIVE:
            Serial.println("Adaptive Scheduling");
            break;
    }

    Serial.println("Live scheduler is ready.");
}


// ----------------------------------------------------------
// Check whether all registered tasks have completed.
// ----------------------------------------------------------

bool Scheduler::isLiveActive() const
{
    return liveModeActive;
}


// ----------------------------------------------------------
// Stop the live scheduler.
// ----------------------------------------------------------

void Scheduler::stopLive()
{
    liveModeActive = false;
    liveRunningTask = nullptr;
    liveExecutedInQuantum = 0;

    Serial.println();
    Serial.println("Live scheduler stopped.");
}


// ----------------------------------------------------------
// Perform one live scheduling step.
// Call this repeatedly from loop().
// ----------------------------------------------------------

void Scheduler::updateLive()
{
    if (!liveModeActive)
        return;

    liveExecutedTask = nullptr;
    // Check whether all registered tasks are complete.
    // Stay active even when all current tasks finish.
    // Future sensor events may add new tasks.
    bool allCompleted = true;

    for (int i = 0; i < taskCount; i++){
        if (tasks[i] != nullptr &&
            tasks[i]->getState() != TaskState::COMPLETED)
        {
            allCompleted = false;
            break;
        }
    }

    if (allCompleted){
        liveRunningTask = nullptr;
        liveCurrentTime++;
        return;
    }

    // ------------------------------------------------------
    // 1. Emergency tasks have the highest precedence.
    // ------------------------------------------------------

    Task* emergencyTask = findEmergencyTask(liveCurrentTime);

    if (emergencyTask != nullptr)
    {
        if (liveRunningTask != nullptr &&
            liveRunningTask != emergencyTask &&
            liveRunningTask->getState() == TaskState::RUNNING)
        {
            liveRunningTask->setState(TaskState::READY);

            Serial.print("Emergency preemption: ");
            Serial.println(liveRunningTask->getName().c_str());
        }

        liveRunningTask = emergencyTask;
        liveRunningTask->setState(TaskState::RUNNING);

        Serial.print("Executing emergency task: ");
        Serial.println(liveRunningTask->getName().c_str());
    }

    // ------------------------------------------------------
    // 2. Select a task if the CPU has no running task.
    // ------------------------------------------------------

    if (liveRunningTask == nullptr ||
        liveRunningTask->getState() == TaskState::COMPLETED)
    {
        liveRunningTask = nullptr;

        // Adaptive scheduling dynamically selects a task.
        if (liveMode == SchedulingMode::ADAPTIVE)
        {
            liveRunningTask = selectAdaptiveTask(liveCurrentTime);
        }
        else
    {
        Task* selectedTask = nullptr;

        // Round Robin: select tasks in circular order.
        if (liveMode == SchedulingMode::ROUND_ROBIN)
        {
            for (int offset = 0; offset < taskCount; offset++)
            {
                int index = (liveRoundRobinNextIndex + offset) % taskCount;

                Task* candidate = tasks[index];

                if (candidate == nullptr ||
                    isEmergency(candidate) ||
                    candidate->getState() == TaskState::COMPLETED ||
                    candidate->getArrivalTime() > liveCurrentTime ||
                    candidate->getRemainingTime() == 0)
                {
                    continue;
                }

                selectedTask = candidate;

                // Next selection starts after this task.
                liveRoundRobinNextIndex = (index + 1) % taskCount;

                break;
            }
        }
        else
        {
            // FCFS and Priority scheduling.
            for (int i = 0; i < taskCount; i++)
            {
                Task* candidate = tasks[i];

                if (candidate == nullptr ||
                    isEmergency(candidate) ||
                    candidate->getState() == TaskState::COMPLETED ||
                    candidate->getArrivalTime() > liveCurrentTime ||
                    candidate->getRemainingTime() == 0)
                {
                    continue;
                }

                if (selectedTask == nullptr)
                {
                    selectedTask = candidate;
                }
                else if (liveMode == SchedulingMode::PRIORITY &&
                         candidate->getPriority() <
                         selectedTask->getPriority())
                {
                    selectedTask = candidate;
                }
            }
        }

        liveRunningTask = selectedTask;
    }

        if (liveRunningTask != nullptr)
        {
            liveRunningTask->setState(TaskState::RUNNING);
            liveExecutedInQuantum = 0;

            if (liveMode == SchedulingMode::ADAPTIVE)
            {
                liveRunningTask->resetAdaptiveWaitingTime();
            }
            
            Serial.println();
            Serial.print("Task selected: ");
            Serial.println(liveRunningTask->getName().c_str());
        }
    }

    // ------------------------------------------------------
    // 3. If no task is ready, advance simulated time.
    // ------------------------------------------------------

    if (liveRunningTask == nullptr)
    {
        liveCurrentTime++;
        return;
    }

    // ------------------------------------------------------
    // 4. Execute one time unit.
    // ------------------------------------------------------

    liveRunningTask->reduceRemainingTime(1);
    liveExecutedTask = liveRunningTask;
    liveCurrentTime++;
    liveExecutedInQuantum++;

    Serial.print("Running: ");
    Serial.print(liveRunningTask->getName().c_str());
    Serial.print(" | Time: ");
    Serial.print(liveCurrentTime);
    Serial.print(" | Remaining: ");
    Serial.println(liveRunningTask->getRemainingTime());

    // Update adaptive waiting time for waiting tasks.
    if (liveMode == SchedulingMode::ADAPTIVE)
    {
        updateAdaptiveWaitingTime(liveRunningTask);
    }

    if (liveMode == SchedulingMode::ADAPTIVE && liveRunningTask->getRemainingTime() > 0)
    {
        Task* nextTask = selectAdaptiveTask(liveCurrentTime);

        if (nextTask != nullptr && nextTask != liveRunningTask)
        {
            long waitingSlack =
                nextTask->getDeadlineSlack(liveCurrentTime);

            long runningRemaining =
                static_cast<long>(
                    liveRunningTask->getRemainingTime()
                );

            int waitingEP =
                calculateEffectivePriority(
                    nextTask, liveCurrentTime
                );

            int runningEP =
                calculateEffectivePriority(
                    liveRunningTask, liveCurrentTime
                );

            if (waitingSlack < runningRemaining &&
                waitingEP < runningEP)
            {
                Serial.println();
                Serial.print("Adaptive Preemption: ");
                Serial.println(liveRunningTask->getName().c_str());

                Serial.print("Preempted By: ");
                Serial.println(nextTask->getName().c_str());

                liveRunningTask->incrementSuspensionCount();

                suspendForAdaptivePreemption(liveRunningTask);
                liveRunningTask->setState(TaskState::READY);

                liveRunningTask = nullptr;
                liveExecutedInQuantum = 0;

                return;
            }
        }
    }

    // ------------------------------------------------------
    // 5. Finish the task if its execution time has expired.
    // ------------------------------------------------------

    if (liveRunningTask->getRemainingTime() == 0)
    {
        liveRunningTask->setCompletionTime(liveCurrentTime);

        unsigned long turnaroundTime =
            liveRunningTask->getCompletionTime() -
            liveRunningTask->getArrivalTime();

        liveRunningTask->setTurnaroundTime(turnaroundTime);

        unsigned long waitingTime =
            turnaroundTime -
            liveRunningTask->getExecutionTime() -
            liveRunningTask->getSuspensionTime();

        liveRunningTask->setWaitingTime(waitingTime);

        liveRunningTask->setDeadlineMissed(
            liveRunningTask->getCompletionTime() >
            liveRunningTask->getDeadline()
        );

        liveRunningTask->setState(TaskState::COMPLETED);

        Serial.print("Completed: ");
        Serial.println(liveRunningTask->getName().c_str());

        Serial.print("Completion time: ");
        Serial.println(liveRunningTask->getCompletionTime());

        Serial.print("Waiting time: ");
        Serial.println(liveRunningTask->getWaitingTime());

        Serial.print("Turnaround time: ");
        Serial.println(liveRunningTask->getTurnaroundTime());

        if (liveRunningTask->getCompletionTime() >
                liveRunningTask->getDeadline())
        {
            Serial.println("Deadline missed.");
        }
        else
        {
            Serial.println("Deadline met.");
        }

        liveRunningTask = nullptr;
        liveExecutedInQuantum = 0;
        return;
    }

    // ------------------------------------------------------
    // 6. Round Robin quantum expiration.
    // ------------------------------------------------------

    if (liveMode == SchedulingMode::ROUND_ROBIN &&
        liveExecutedInQuantum >= liveTimeQuantum)
    {
        liveRunningTask->setState(TaskState::READY);

        Serial.print("Quantum expired: ");
        Serial.println(liveRunningTask->getName().c_str());

        liveRunningTask = nullptr;
        liveExecutedInQuantum = 0;
    }
}
Task* Scheduler::consumeExecutedTask(){
    Task* executed = liveExecutedTask;
    liveExecutedTask = nullptr;
    return executed;
}
unsigned long Scheduler::getLiveCurrentTime() const
{
    return liveCurrentTime;
}