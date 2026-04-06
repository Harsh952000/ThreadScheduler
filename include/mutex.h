#pragma once
/*
 * mutex.h — Simulated Mutex with deadlock detection
 *
 * WHY SIMULATE A MUTEX?
 * A real mutex (pthread_mutex) blocks the calling OS thread.
 * In our simulation, "blocking" means moving a Thread to BLOCKED state
 * and putting it in the mutex's wait queue.
 *
 * DEADLOCK DETECTION:
 * We build a "wait-for graph": if Thread A waits for mutex held by Thread B,
 * and Thread B waits for mutex held by Thread A → cycle → DEADLOCK.
 *
 * This is exactly what Linux's lockdep does for kernel mutexes.
 *
 * DEADLOCK CONDITIONS (Coffman, 1971):
 * 1. Mutual exclusion   — only one thread holds at a time ✓ (our mutex)
 * 2. Hold and wait      — thread holds one, waits for another ✓ (our sim)
 * 3. No preemption      — mutex not taken by force ✓ (our sim)
 * 4. Circular wait      — A waits for B, B waits for A ✓ (we detect this)
 */

#include "thread.h"
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <memory>
#include <vector>
#include <optional>

class SimMutex {
public:
    explicit SimMutex(std::string name);

    // Try to acquire the mutex.
    // Returns true if acquired, false if thread is now BLOCKED (queued).
    bool tryLock(std::shared_ptr<Thread> thread);

    // Release the mutex.
    // Returns the next thread to wake up (if any).
    std::shared_ptr<Thread> unlock(std::shared_ptr<Thread> holder);

    const std::string& name()   const { return name_; }
    bool               isHeld() const { return holder_ != nullptr; }
    int                holderId() const;

private:
    std::string                       name_;
    std::shared_ptr<Thread>           holder_;         // current owner
    std::queue<std::shared_ptr<Thread>> waitQueue_;    // blocked threads
};

// ── Deadlock Detector ──────────────────────────────────────────────────────
/*
 * Maintains a wait-for graph:
 *   waitsFor_[A] = B  means "Thread A is waiting for a mutex held by Thread B"
 *
 * Cycle detection via DFS — O(V+E) where V=threads, E=wait relationships.
 */
class DeadlockDetector {
public:
    // Record that 'waiter' is waiting for a mutex held by 'holder'
    void addWait(int waiterId, int holderId);

    // Remove wait relationship (thread got the mutex or was unblocked)
    void removeWait(int waiterId);

    // Check for cycles — returns chain of thread IDs forming the deadlock
    // Empty vector means no deadlock.
    std::vector<int> detectCycle() const;

    void printGraph() const;

private:
    // waitsFor_[threadId] = threadId it's waiting for
    std::unordered_map<int, int> waitsFor_;

    bool dfs(int node, std::unordered_set<int>& visited,
             std::unordered_set<int>& recStack,
             std::vector<int>& cycle) const;
};
