/*
 * mutex.cpp — Simulated mutex + deadlock detection implementation
 */

#include "mutex.h"
#include <iostream>
#include <stdexcept>

// ── SimMutex ──────────────────────────────────────────────────────────────

SimMutex::SimMutex(std::string name) : name_(std::move(name)) {}

int SimMutex::holderId() const {
    return holder_ ? holder_->id() : -1;
}

bool SimMutex::tryLock(std::shared_ptr<Thread> thread) {
    if (!holder_) {
        holder_ = thread;
        return true;
    }
    // Mutex held — queue the thread (caller is responsible for state)
    waitQueue_.push(thread);
    return false;
}

std::shared_ptr<Thread> SimMutex::unlock(std::shared_ptr<Thread> holder) {
    if (holder_ != holder)
        throw std::runtime_error("Thread " + holder->name() +
                                 " tried to unlock mutex it doesn't hold: " + name_);
    holder_ = nullptr;

    if (!waitQueue_.empty()) {
        // Wake up next waiting thread
        auto next = waitQueue_.front();
        waitQueue_.pop();
        holder_ = next;
        next->setReady();
        return next;
    }
    return nullptr;
}

// ── DeadlockDetector ──────────────────────────────────────────────────────

void DeadlockDetector::addWait(int waiterId, int holderId) {
    waitsFor_[waiterId] = holderId;
}

void DeadlockDetector::removeWait(int waiterId) {
    waitsFor_.erase(waiterId);
}

/*
 * DFS cycle detection on the wait-for graph.
 *
 * A cycle means deadlock:
 *   Thread 1 → waits for → Thread 2 → waits for → Thread 1  ← DEADLOCK
 *
 * Algorithm:
 * - visited: nodes we've fully explored (no cycle through them)
 * - recStack: nodes in the current DFS path (cycle if we revisit one)
 */
bool DeadlockDetector::dfs(int node,
                            std::unordered_set<int>& visited,
                            std::unordered_set<int>& recStack,
                            std::vector<int>& cycle) const {
    visited.insert(node);
    recStack.insert(node);

    auto it = waitsFor_.find(node);
    if (it != waitsFor_.end()) {
        int next = it->second;
        if (recStack.count(next)) {
            // Found cycle — reconstruct it
            cycle.push_back(next);
            cycle.push_back(node);
            return true;
        }
        if (!visited.count(next)) {
            if (dfs(next, visited, recStack, cycle)) {
                cycle.push_back(node);
                return true;
            }
        }
    }

    recStack.erase(node);
    return false;
}

std::vector<int> DeadlockDetector::detectCycle() const {
    std::unordered_set<int> visited;
    std::unordered_set<int> recStack;
    std::vector<int>        cycle;

    for (const auto& [node, _] : waitsFor_) {
        if (!visited.count(node)) {
            if (dfs(node, visited, recStack, cycle)) {
                std::reverse(cycle.begin(), cycle.end());
                return cycle;
            }
        }
    }
    return {};  // no cycle = no deadlock
}

void DeadlockDetector::printGraph() const {
    std::cout << "  Wait-for graph:\n";
    for (const auto& [waiter, holder] : waitsFor_)
        std::cout << "    Thread[" << waiter << "] → Thread[" << holder << "]\n";
    if (waitsFor_.empty())
        std::cout << "    (empty — no waiting)\n";
}
