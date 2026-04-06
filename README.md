# Thread Scheduler Simulator — C++17

> **Why simulate a thread scheduler?**
> Every OS kernel has one. Understanding how the scheduler decides *which*
> thread runs next, how mutexes block threads, and how deadlocks form —
> these are fundamental systems concepts that every systems developer must know.
> This project implements them from scratch in pure C++17, no OS syscalls needed.

---

## What this simulates

| Concept | Where implemented |
|---|---|
| Thread state machine (NEW → READY → RUNNING → BLOCKED → DONE) | `thread.h/cpp` |
| Round Robin scheduling (time quantum, preemption) | `scheduler.cpp` |
| Priority scheduling (max-heap, always run highest priority) | `scheduler.cpp` |
| Context switch simulation | `Scheduler::contextSwitch()` |
| Mutex with wait queue (FIFO wakeup) | `mutex.h/cpp` |
| Deadlock detection via wait-for graph + DFS cycle detection | `DeadlockDetector` |
| Wait time + turnaround time metrics | `Thread::printStats()` |

---

## Demo Output

### Demo 1 — Round Robin (quantum = 20ms)
```
[tick 0ms]   Running: Thread-A (remaining: 60ms)
[tick 20ms]  Running: Thread-B (remaining: 20ms)  → DONE at 40ms
[tick 40ms]  Running: Thread-C (remaining: 80ms)
[tick 60ms]  Running: Thread-D (remaining: 40ms)
[tick 80ms]  Running: Thread-A (remaining: 40ms)
...
✅ All threads completed at 200ms
Average wait time: 85ms
```

### Demo 2 — Priority Scheduling
```
Urgent    (priority=15) → runs first,  done at 20ms,  wait=0ms
High-Prio (priority=10) → runs second, done at 80ms,  wait=40ms
Mid-Prio  (priority=5)  → runs third,  done at 140ms, wait=80ms
Low-Prio  (priority=1)  → runs last,   done at 200ms, wait=120ms
```
Higher priority → less wait time. Observable starvation risk for low-priority threads.

### Demo 3 — Deadlock Detection
```
Thread-1 acquires MutexA: ✓
Thread-2 acquires MutexB: ✓
Thread-1 tries MutexB:    BLOCKED → waiting for T2
Thread-2 tries MutexA:    BLOCKED → waiting for T1

Wait-for graph:
  Thread[1] → Thread[2]
  Thread[2] → Thread[1]

⚠️  DEADLOCK DETECTED!
   Cycle: T1 → T2 → T1

💡 Prevention: always acquire locks in the same order
```

### Demo 4 — Mutex Contention
```
Worker-0 acquires mutex: ✓
Worker-1 tries mutex:    BLOCKED — queued
Worker-2 tries mutex:    BLOCKED — queued
Worker-0 releases → Worker-1 woken (READY)
Worker-1 releases → Worker-2 woken (READY)
✅ FIFO wakeup — no starvation
```

---

## Key Design Decisions

**1. Thread state machine with validated transitions**
```cpp
void Thread::setRunning() {
    if (state_ != ThreadState::READY)
        throw std::runtime_error("Can only run a READY thread");
    state_ = ThreadState::RUNNING;
}
```
Invalid transitions throw — catches scheduler bugs early.
Same idea as Linux's `BUG_ON()` for invalid task state transitions.

**2. Two ready queues, one interface**
- Round Robin: `std::deque` — FIFO, push_back / pop_front
- Priority: `std::priority_queue` with custom comparator — always O(log n) pick

Both implement the same `pickNext()` / `enqueue()` interface — adding a new
policy (e.g., Shortest Job First) requires zero changes to the simulation loop.

**3. Deadlock detection — DFS on wait-for graph**
```
waitsFor_[1] = 2   (Thread 1 waits for Thread 2)
waitsFor_[2] = 1   (Thread 2 waits for Thread 1)
```
DFS finds the cycle in O(V+E). Same algorithm as Linux's `lockdep` validator.

**4. std::priority_queue with lambda comparator**
```cpp
struct PriorityCompare {
    bool operator()(const shared_ptr<Thread>& a,
                    const shared_ptr<Thread>& b) const {
        return a->priority() < b->priority();  // max-heap
    }
};
std::priority_queue<..., PriorityCompare> pq;
```
STL's heap gives us O(log n) insert and O(1) peek at highest priority.

---

## OS Concepts Covered

| OS Concept | This project |
|---|---|
| Process/Thread states | `ThreadState` enum + validated transitions |
| Round Robin | `std::deque`, quantum-based preemption |
| Priority scheduling | `std::priority_queue`, preemptive |
| Context switch | `contextSwitch()` + `remainingMs_` per thread |
| Mutex | `SimMutex` + FIFO wait queue |
| Deadlock (all 4 Coffman conditions) | demonstrated in Demo 3 |
| Deadlock detection | `DeadlockDetector` — DFS cycle detection |
| Wait time / turnaround time | `Thread::printStats()` |
| Starvation | visible in Priority demo (Low-Prio waits longest) |

---

## Build

```bash
g++ -std=c++17 -O2 -Iinclude src/*.cpp -o scheduler -lpthread
./scheduler
```

Or with CMake:
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./scheduler
```
