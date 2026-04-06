#pragma once
/*
 * thread.h — Thread representation
 *
 * WHY THIS PROJECT?
 * Every OS kernel has a thread scheduler. Understanding HOW it works
 * — states, context switches, queues — is fundamental systems knowledge.
 *
 * We simulate in pure C++ (no OS syscalls needed) using:
 *   - std::function   → task the thread runs
 *   - std::chrono     → time tracking
 *   - State machine   → READY → RUNNING → BLOCKED/DONE
 *
 * This is exactly what Linux's task_struct models, minus the kernel code.
 *
 * THREAD STATES:
 *
 *          ┌─────────────────────────────┐
 *          │                             ▼
 *  NEW → READY → RUNNING → BLOCKED → READY
 *                    │
 *                    └──→ DONE
 *
 *  NEW     : just created, not yet in scheduler
 *  READY   : waiting for CPU
 *  RUNNING : currently executing (only 1 at a time on single-core sim)
 *  BLOCKED : waiting for a resource (mutex, I/O, sleep)
 *  DONE    : finished execution
 */

#include <string>
#include <functional>
#include <chrono>
#include <vector>

using Clock     = std::chrono::steady_clock;
using TimePoint = std::chrono::time_point<Clock>;
using Ms        = std::chrono::milliseconds;

// ── Thread state machine ───────────────────────────────────────────────────
enum class ThreadState {
    NEW,
    READY,
    RUNNING,
    BLOCKED,
    DONE,
};

std::string stateToString(ThreadState s);

// ── Thread class ───────────────────────────────────────────────────────────
class Thread {
public:
    using Task = std::function<void()>;

    Thread(int id, std::string name, Task task, int priority = 0, int burstMs = 100);

    // Accessors
    int              id()        const { return id_;        }
    const std::string& name()   const { return name_;      }
    ThreadState      state()    const { return state_;      }
    int              priority() const { return priority_;   }
    int              burstMs()  const { return burstMs_;    }
    int              remainingMs() const { return remainingMs_; }
    int              waitTime() const { return totalWaitMs_; }
    int              turnaroundTime() const { return turnaroundMs_; }

    // State transitions
    void setReady();
    void setRunning();
    void setBlocked();
    void setDone();

    // Execute one time quantum (returns true if still has work left)
    bool executeQuantum(int quantumMs);

    // Track wait time (called each tick when READY but not RUNNING)
    void addWaitTime(int ms);

    // Stats
    void printStats() const;

private:
    int         id_;
    std::string name_;
    Task        task_;
    int         priority_;      // higher = more important
    int         burstMs_;       // total CPU time needed
    int         remainingMs_;   // CPU time still needed
    ThreadState state_;

    // Metrics
    int         totalWaitMs_    = 0;
    int         turnaroundMs_   = 0;
    TimePoint   arrivalTime_;
    TimePoint   startTime_;
    TimePoint   finishTime_;
};
