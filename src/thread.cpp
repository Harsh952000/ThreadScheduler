/*
 * thread.cpp — Thread state machine implementation
 */

#include "thread.h"
#include <iostream>
#include <iomanip>
#include <stdexcept>

std::string stateToString(ThreadState s) {
    switch (s) {
        case ThreadState::NEW:     return "NEW";
        case ThreadState::READY:   return "READY";
        case ThreadState::RUNNING: return "RUNNING";
        case ThreadState::BLOCKED: return "BLOCKED";
        case ThreadState::DONE:    return "DONE";
    }
    return "?";
}

Thread::Thread(int id, std::string name, Task task, int priority, int burstMs)
    : id_(id), name_(std::move(name)), task_(std::move(task)),
      priority_(priority), burstMs_(burstMs), remainingMs_(burstMs),
      state_(ThreadState::NEW), arrivalTime_(Clock::now()) {}

// ── State transitions ─────────────────────────────────────────────────────
// Each transition validates the previous state — invalid transitions throw.
// This is the state machine pattern — same idea as how Linux validates
// task state transitions in schedule().

void Thread::setReady() {
    if (state_ == ThreadState::DONE)
        throw std::runtime_error("Cannot ready a DONE thread: " + name_);
    state_ = ThreadState::READY;
}

void Thread::setRunning() {
    if (state_ != ThreadState::READY)
        throw std::runtime_error("Can only run a READY thread: " + name_);
    state_ = ThreadState::RUNNING;
    if (startTime_ == TimePoint{}) startTime_ = Clock::now();  // first run
}

void Thread::setBlocked() {
    if (state_ != ThreadState::RUNNING)
        throw std::runtime_error("Can only block a RUNNING thread: " + name_);
    state_ = ThreadState::BLOCKED;
}

void Thread::setDone() {
    state_      = ThreadState::DONE;
    finishTime_ = Clock::now();
    // Turnaround = finish - arrival (total time from creation to completion)
    turnaroundMs_ = static_cast<int>(
        std::chrono::duration_cast<Ms>(finishTime_ - arrivalTime_).count());
}

// ── Execute one quantum ───────────────────────────────────────────────────
bool Thread::executeQuantum(int quantumMs) {
    if (state_ != ThreadState::RUNNING)
        throw std::runtime_error("Cannot execute non-RUNNING thread");

    int executed = std::min(quantumMs, remainingMs_);
    remainingMs_ -= executed;

    if (remainingMs_ <= 0) {
        task_();        // actually run the user task
        setDone();
        return false;   // thread finished
    }
    return true;        // still has work, preempted
}

void Thread::addWaitTime(int ms) {
    totalWaitMs_ += ms;
}

// ── Stats ─────────────────────────────────────────────────────────────────
void Thread::printStats() const {
    std::cout << "  Thread[" << id_ << "] " << std::left << std::setw(12) << name_
              << "  priority=" << priority_
              << "  burst="    << burstMs_    << "ms"
              << "  wait="     << totalWaitMs_ << "ms"
              << "  state="    << stateToString(state_)
              << "\n";
}
