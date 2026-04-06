#pragma once
/*
 * scheduler.h — CPU Scheduler Simulation
 *
 * Implements two classic scheduling algorithms:
 *
 * 1. ROUND ROBIN (RR)
 *    Each thread gets a fixed time quantum. After quantum expires,
 *    preempt and move to back of ready queue. Fair, prevents starvation.
 *    Used by: Linux CFS (conceptually), most general-purpose OSes.
 *
 *    Ready queue: [T1, T2, T3] → run T1 for quantum → [T2, T3, T1]
 *
 * 2. PRIORITY SCHEDULING (Preemptive)
 *    Always run highest-priority READY thread.
 *    If higher-priority thread becomes READY, preempt current thread.
 *    Used by: real-time systems, Linux with SCHED_FIFO/SCHED_RR.
 *
 *    Ready queue (max-heap by priority): always pick highest priority.
 *
 * KEY CONCEPTS DEMONSTRATED:
 * - Context switch: saving/restoring which thread runs (simulated by
 *   tracking currentThread_ and remainingMs_)
 * - Preemption: forcibly stopping a thread before it finishes
 * - Starvation: low-priority threads never getting CPU (shown in demo)
 * - Turnaround time: total time from arrival to completion
 * - Wait time: time spent in READY state waiting for CPU
 */

#include "thread.h"
#include "mutex.h"
#include <deque>
#include <queue>
#include <vector>
#include <memory>
#include <functional>
#include <string>

// ── Scheduling algorithm choice ───────────────────────────────────────────
enum class SchedulePolicy {
    ROUND_ROBIN,
    PRIORITY,
};

// ── Scheduler ─────────────────────────────────────────────────────────────
class Scheduler {
public:
    explicit Scheduler(SchedulePolicy policy, int quantumMs = 20);

    // Add a thread to the scheduler
    void addThread(std::shared_ptr<Thread> thread);

    // Run simulation until all threads complete or deadlock detected
    void run();

    // Print final statistics
    void printStats() const;

private:
    SchedulePolicy                         policy_;
    int                                    quantumMs_;
    std::vector<std::shared_ptr<Thread>>   allThreads_;
    std::shared_ptr<Thread>                current_;    // running thread
    DeadlockDetector                       deadlock_;

    // Ready queues — different structure per policy
    // RR: deque (FIFO)
    std::deque<std::shared_ptr<Thread>>    rrQueue_;

    // Priority: max-heap (highest priority first)
    struct PriorityCompare {
        bool operator()(const std::shared_ptr<Thread>& a,
                        const std::shared_ptr<Thread>& b) const {
            return a->priority() < b->priority();  // max-heap
        }
    };
    std::priority_queue<std::shared_ptr<Thread>,
                        std::vector<std::shared_ptr<Thread>>,
                        PriorityCompare> priorityQueue_;

    // Pick next thread to run
    std::shared_ptr<Thread> pickNext();

    // Context switch to next thread
    void contextSwitch(std::shared_ptr<Thread> next);

    // Move thread back to ready queue after preemption
    void enqueue(std::shared_ptr<Thread> thread);

    // Check if any threads still need CPU
    bool hasWork() const;

    // Logging
    void log(const std::string& msg) const;

    int tick_ = 0;  // simulation time in ms
};
