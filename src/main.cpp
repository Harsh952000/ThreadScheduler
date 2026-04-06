/*
 * main.cpp — Thread Scheduler Simulator demos
 *
 * Demonstrates:
 *   1. Round Robin scheduling
 *   2. Priority scheduling
 *   3. Deadlock detection
 */

#include "thread.h"
#include "scheduler.h"
#include "mutex.h"
#include <iostream>
#include <memory>
#include <chrono>
#include <thread>

// ── Helper to make a thread ───────────────────────────────────────────────
static std::shared_ptr<Thread> makeThread(
    int id, std::string name, int burstMs, int priority = 0)
{
    auto task = [name]() {
        // Simulated work — in real OS this would be actual computation
        std::cout << "    [" << name << " executing task]\n";
    };
    return std::make_shared<Thread>(id, name, task, priority, burstMs);
}

// ── Demo 1: Round Robin ───────────────────────────────────────────────────
/*
 * 4 threads, each needing different CPU bursts.
 * Quantum = 20ms. Each thread gets 20ms then yields.
 *
 * Expected order: T0→T1→T2→T3→T0→T1→T2→T3→...
 * Short threads finish early, long threads wait longer.
 */
void demoRoundRobin() {
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "DEMO 1: Round Robin Scheduling\n";
    std::cout << std::string(50, '=') << "\n";
    std::cout << "4 threads with different burst times, quantum=20ms\n";

    Scheduler sched(SchedulePolicy::ROUND_ROBIN, 20);

    sched.addThread(makeThread(0, "Thread-A", 60));   // needs 3 quanta
    sched.addThread(makeThread(1, "Thread-B", 20));   // needs 1 quantum
    sched.addThread(makeThread(2, "Thread-C", 80));   // needs 4 quanta
    sched.addThread(makeThread(3, "Thread-D", 40));   // needs 2 quanta

    sched.run();
    sched.printStats();
}

// ── Demo 2: Priority Scheduling ───────────────────────────────────────────
/*
 * 4 threads with different priorities.
 * Higher number = higher priority. Preemptive.
 *
 * Thread-High (priority=10) always runs first.
 * Thread-Low (priority=1) might starve if high-priority threads keep arriving.
 */
void demoPriority() {
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "DEMO 2: Priority Scheduling (Preemptive)\n";
    std::cout << std::string(50, '=') << "\n";
    std::cout << "Higher priority threads always run first\n";

    Scheduler sched(SchedulePolicy::PRIORITY, 20);

    sched.addThread(makeThread(0, "Low-Prio",    80, 1));   // priority 1
    sched.addThread(makeThread(1, "Mid-Prio",    60, 5));   // priority 5
    sched.addThread(makeThread(2, "High-Prio",   40, 10));  // priority 10
    sched.addThread(makeThread(3, "Urgent",      20, 15));  // priority 15 — highest

    sched.run();
    sched.printStats();
}

// ── Demo 3: Deadlock Detection ────────────────────────────────────────────
/*
 * Classic dining philosophers simplified to 2 threads + 2 mutexes.
 *
 * Thread-1: locks MutexA, then tries MutexB
 * Thread-2: locks MutexB, then tries MutexA
 *
 * → Deadlock! T1 waits for T2, T2 waits for T1 → cycle in wait-for graph.
 *
 * This is exactly what happens in production systems when locks are
 * acquired in inconsistent order. Solution: always acquire locks in the
 * same global order (lock ordering / lock hierarchy).
 */
void demoDeadlock() {
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "DEMO 3: Deadlock Detection\n";
    std::cout << std::string(50, '=') << "\n";
    std::cout << "Thread-1 holds MutexA, waits for MutexB\n";
    std::cout << "Thread-2 holds MutexB, waits for MutexA\n";
    std::cout << "→ Circular wait → DEADLOCK\n\n";

    auto mutexA = std::make_shared<SimMutex>("MutexA");
    auto mutexB = std::make_shared<SimMutex>("MutexB");

    auto t1 = makeThread(1, "Thread-1", 100, 0);
    auto t2 = makeThread(2, "Thread-2", 100, 0);

    t1->setReady();
    t2->setReady();

    // Simulate: T1 acquires MutexA
    t1->setRunning();
    bool t1GotA = mutexA->tryLock(t1);
    std::cout << "Thread-1 acquires MutexA: " << (t1GotA ? "✓" : "blocked") << "\n";

    // Simulate: T2 acquires MutexB
    t1->setReady();
    t2->setRunning();
    bool t2GotB = mutexB->tryLock(t2);
    std::cout << "Thread-2 acquires MutexB: " << (t2GotB ? "✓" : "blocked") << "\n";

    // Now T1 tries MutexB → blocked (held by T2)
    t2->setReady();
    t1->setRunning();
    bool t1GotB = mutexB->tryLock(t1);
    std::cout << "Thread-1 tries MutexB:    " << (t1GotB ? "✓" : "BLOCKED → waiting for T2") << "\n";

    // Now T2 tries MutexA → blocked (held by T1)
    t2->setRunning();
    bool t2GotA = mutexA->tryLock(t2);
    std::cout << "Thread-2 tries MutexA:    " << (t2GotA ? "✓" : "BLOCKED → waiting for T1") << "\n";

    // Build wait-for graph
    DeadlockDetector detector;
    // T1 is blocked waiting for MutexB held by T2
    detector.addWait(t1->id(), t2->id());
    // T2 is blocked waiting for MutexA held by T1
    detector.addWait(t2->id(), t1->id());

    std::cout << "\n";
    detector.printGraph();

    auto cycle = detector.detectCycle();
    if (!cycle.empty()) {
        std::cout << "\n⚠️  DEADLOCK DETECTED!\n";
        std::cout << "   Cycle: ";
        for (int id : cycle) std::cout << "T" << id << " → ";
        std::cout << "T" << cycle[0] << "\n";
        std::cout << "\n💡 Prevention: always acquire locks in the same order\n";
        std::cout << "   (Lock ordering: always MutexA before MutexB)\n";
    } else {
        std::cout << "No deadlock found.\n";
    }
}

// ── Demo 4: Mixed — Multiple threads sharing a mutex ─────────────────────
void demoMutexContention() {
    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "DEMO 4: Mutex Contention\n";
    std::cout << std::string(50, '=') << "\n";
    std::cout << "3 threads compete for 1 mutex — only 1 holds at a time.\n";
    std::cout << "Blocked threads are queued and woken in FIFO order.\n\n";

    SimMutex mutex("SharedResource");

    // Simulate 3 threads trying to acquire — using IDs directly
    // (no state machine here, just mutex queue logic)
    auto worker = [](int id, const std::string& name) {
        return std::make_shared<Thread>(id, name, [](){}, 0, 60);
    };

    auto t0 = worker(0, "Worker-0");
    auto t1 = worker(1, "Worker-1");
    auto t2 = worker(2, "Worker-2");

    // All start READY
    t0->setReady(); t1->setReady(); t2->setReady();

    // T0 runs, acquires mutex
    t0->setRunning();
    std::cout << "Worker-0 acquires mutex:  ✓ acquired\n";
    mutex.tryLock(t0);   // succeeds, t0 stays RUNNING

    // T1 and T2 try while mutex is held → BLOCKED and queued
    bool r1 = mutex.tryLock(t1);  // sets t1 → BLOCKED
    std::cout << "Worker-1 tries mutex:     " << (r1 ? "acquired" : "BLOCKED — added to wait queue") << "\n";

    bool r2 = mutex.tryLock(t2);  // sets t2 → BLOCKED
    std::cout << "Worker-2 tries mutex:     " << (r2 ? "acquired" : "BLOCKED — added to wait queue") << "\n";

    // T0 done — unlock wakes T1
    std::cout << "\nWorker-0 finishes, releases mutex\n";
    auto woken1 = mutex.unlock(t0);
    t0->setDone();
    if (woken1)
        std::cout << "  → " << woken1->name()
                  << " woken (state: " << stateToString(woken1->state()) << ")\n";

    // T1 done — unlock wakes T2
    std::cout << "Worker-1 finishes, releases mutex\n";
    auto woken2 = mutex.unlock(woken1);
    if (woken1) woken1->setDone();
    if (woken2)
        std::cout << "  → " << woken2->name()
                  << " woken (state: " << stateToString(woken2->state()) << ")\n";

    if (woken2) woken2->setDone();
    std::cout << "\n✅ All workers got mutex access in FIFO order — no starvation\n";
}

// ── Main ──────────────────────────────────────────────────────────────────
int main() {
    std::cout << "╔════════════════════════════════════════════════╗\n";
    std::cout << "║     Thread Scheduler Simulator in C++17        ║\n";
    std::cout << "╚════════════════════════════════════════════════╝\n";

    demoRoundRobin();
    demoPriority();
    demoMutexContention();
    demoDeadlock();

    std::cout << "\n" << std::string(50, '=') << "\n";
    std::cout << "All demos complete.\n";
    return 0;
}
