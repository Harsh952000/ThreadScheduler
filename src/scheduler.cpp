/*
 * scheduler.cpp — Scheduling algorithm implementations
 *
 * Simulation model:
 * - Each tick = quantumMs milliseconds of simulated time
 * - One thread runs per tick (single-core simulation)
 * - After each quantum: check if thread done or preempt → pick next
 */

#include "scheduler.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>

Scheduler::Scheduler(SchedulePolicy policy, int quantumMs)
    : policy_(policy), quantumMs_(quantumMs) {}

void Scheduler::addThread(std::shared_ptr<Thread> thread) {
    allThreads_.push_back(thread);
    thread->setReady();
    enqueue(thread);
}

// ── Queue management ──────────────────────────────────────────────────────

void Scheduler::enqueue(std::shared_ptr<Thread> thread) {
    if (policy_ == SchedulePolicy::ROUND_ROBIN) {
        rrQueue_.push_back(thread);
    } else {
        priorityQueue_.push(thread);
    }
}

std::shared_ptr<Thread> Scheduler::pickNext() {
    if (policy_ == SchedulePolicy::ROUND_ROBIN) {
        if (rrQueue_.empty()) return nullptr;
        auto next = rrQueue_.front();
        rrQueue_.pop_front();
        return next;
    } else {
        if (priorityQueue_.empty()) return nullptr;
        auto next = priorityQueue_.top();
        priorityQueue_.pop();
        return next;
    }
}

bool Scheduler::hasWork() const {
    bool anyReady = !rrQueue_.empty() ||
                    (policy_ == SchedulePolicy::PRIORITY && !priorityQueue_.empty());
    bool currentRunning = current_ && current_->state() == ThreadState::RUNNING;
    return anyReady || currentRunning;
}

// ── Context switch ─────────────────────────────────────────────────────────
/*
 * A real context switch saves CPU registers (PC, SP, general regs) to the
 * outgoing thread's TCB (Task Control Block) and restores them from the
 * incoming thread's TCB.
 *
 * In our simulation: we just update current_ and log the switch.
 * The "register state" is captured in remainingMs_ per thread.
 */
void Scheduler::contextSwitch(std::shared_ptr<Thread> next) {
    if (current_ && current_ != next) {
        log("  ← context switch from " + current_->name() +
            " → " + next->name());
    }
    current_ = next;
    next->setRunning();
}

// ── Main simulation loop ──────────────────────────────────────────────────
void Scheduler::run() {
    std::string policyName = (policy_ == SchedulePolicy::ROUND_ROBIN)
                           ? "Round Robin" : "Priority";
    std::cout << "\n╔══════════════════════════════════════════════╗\n";
    std::cout << "║  Scheduler: " << std::left << std::setw(32) << policyName << "║\n";
    std::cout << "║  Quantum: " << std::left << std::setw(34) << (std::to_string(quantumMs_) + "ms") << "║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";

    while (hasWork()) {
        // ── Pick next thread if no current ────────────────────────────────
        if (!current_ || current_->state() != ThreadState::RUNNING) {
            auto next = pickNext();
            if (!next) {
                // No ready thread — all blocked (potential deadlock)
                auto cycle = deadlock_.detectCycle();
                if (!cycle.empty()) {
                    std::cout << "\n⚠️  DEADLOCK DETECTED at tick " << tick_ << "ms!\n";
                    std::cout << "   Cycle: ";
                    for (int id : cycle) std::cout << "T" << id << " → ";
                    std::cout << "T" << cycle[0] << "\n";
                    deadlock_.printGraph();
                    return;
                }
                log("  [idle — all threads blocked]");
                tick_ += quantumMs_;
                continue;
            }
            contextSwitch(next);
        }

        // ── Run current thread for one quantum ────────────────────────────
        log("  [tick " + std::to_string(tick_) + "ms] Running: " +
            current_->name() +
            " (remaining: " + std::to_string(current_->remainingMs()) + "ms)");

        // Update wait times for all READY threads
        for (auto& t : allThreads_) {
            if (t->state() == ThreadState::READY && t != current_)
                t->addWaitTime(quantumMs_);
        }

        bool stillRunning = current_->executeQuantum(quantumMs_);
        tick_ += quantumMs_;

        if (!stillRunning) {
            // Thread finished
            log("  ✓ " + current_->name() + " DONE at " + std::to_string(tick_) + "ms");
            auto done = current_;
            current_ = nullptr;

            // Pick next immediately
            auto next = pickNext();
            if (next) contextSwitch(next);

        } else {
            // Thread preempted — put back in queue
            current_->setReady();

            // Priority: check if something higher priority arrived
            auto next = pickNext();
            if (!next) {
                // Nothing else ready — keep running same thread
                current_->setReady();  // re-ready it
                enqueue(current_);
                current_ = nullptr;
            } else {
                enqueue(current_);    // back of queue
                current_ = nullptr;
                contextSwitch(next);
            }
        }
    }

    std::cout << "\n✅ All threads completed at " << tick_ << "ms\n";
}

// ── Stats ─────────────────────────────────────────────────────────────────
void Scheduler::printStats() const {
    std::cout << "\n📊 Thread Statistics:\n";
    std::cout << std::string(60, '-') << "\n";

    double totalWait      = 0;
    double totalTurnaround = 0;

    for (const auto& t : allThreads_) {
        t->printStats();
        totalWait       += t->waitTime();
        totalTurnaround += t->turnaroundTime();
    }

    int n = allThreads_.size();
    std::cout << std::string(60, '-') << "\n";
    std::cout << std::fixed << std::setprecision(1);
    std::cout << "  Average wait time:       " << totalWait / n       << "ms\n";
    std::cout << "  Average turnaround time: " << totalTurnaround / n << "ms\n";
}

void Scheduler::log(const std::string& msg) const {
    std::cout << msg << "\n";
}
