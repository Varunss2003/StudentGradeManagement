#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// FILE: ReportGenerator.h
// TOPIC: std::thread, std::mutex, std::lock_guard, File I/O
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 CONCEPT: Threading (std::thread)
//   A thread is an independent path of execution in a program.
//   By default, your C++ program runs on ONE thread (the main thread).
//   You can spawn additional threads to do work concurrently.
//
//   Here, we spawn a background thread to write a report file.
//   The main thread continues (user can keep using the menu).
//   The background thread writes the file simultaneously.
//
//   WHY useful in real systems?
//   → In a trading system, one thread handles orders,
//     another logs to disk, another monitors risk — concurrently.
//
// 🔑 CONCEPT: std::mutex + std::lock_guard
//   A mutex (mutual exclusion) prevents two threads from accessing
//   shared data at the same time (data race → undefined behavior).
//
//   std::lock_guard<std::mutex> lock(mtx);
//   → locks the mutex when created
//   → automatically UNLOCKS when it goes out of scope (RAII pattern)
//   → safer than manual lock()/unlock() — no forgetting to unlock
//
//   RAII = Resource Acquisition Is Initialization
//   → tie resource lifetime to object lifetime
//   → same pattern as unique_ptr (owns memory), lock_guard (owns lock)
//
// ─────────────────────────────────────────────────────────────────────────────

#include "GradeBook.h"
#include <thread>    // std::thread
#include <mutex>     // std::mutex, std::lock_guard
#include <fstream>   // std::ofstream — write to file
#include <chrono>    // std::chrono::seconds — for sleep
#include <atomic>    // std::atomic<bool> — thread-safe boolean flag
#include <iostream>
#include <iomanip>
#include <ctime>     // for timestamp

class ReportGenerator {
private:
    // ─────────────────────────────────────────────────────────────────────
    // 🔑 CONCEPT: std::atomic<bool>
    //   When multiple threads read/write a variable, you MUST ensure
    //   thread-safety. For simple flags, atomic is lighter than mutex.
    //
    //   atomic guarantees: read-modify-write operations are indivisible.
    //   No partial reads. No torn writes.
    //
    //   isRunning: tracks if a report thread is already active
    //   (we prevent launching two report threads simultaneously)
    // ─────────────────────────────────────────────────────────────────────
    std::atomic<bool> isRunning{false};

    // Mutex protecting access to GradeBook data during report generation
    // (The main thread might add students while report is being written)
    mutable std::mutex bookMutex;

    // The thread object — holds the background thread
    std::thread reportThread;

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 The actual report-writing function — runs on background thread
    //
    //   Takes a COPY of student data snapshot (avoids holding lock too long)
    //   Writes formatted report to "report.txt"
    //
    //   Data flow:
    //   1. Lock mutex → snapshot data → unlock
    //   2. Write to file (no lock needed — working on snapshot)
    //   3. Signal completion via isRunning = false
    // ─────────────────────────────────────────────────────────────────────
    void generateReport(const GradeBook& book, const std::string& filename) {
        std::cout << "\n  [Thread] 📝 Report generation started in background...\n";

        // ── Snapshot phase: lock and read data ───────────────────────────
        // We collect what we need quickly, then release the lock.
        // This way the main thread isn't blocked for long.
        std::vector<std::tuple<std::string, std::string, std::string, float>> snapshot;
        {
            // lock_guard scope — locks here, unlocks when '}' is reached
            std::lock_guard<std::mutex> lock(bookMutex);

            for (const auto& s : book.getStudents()) {
                snapshot.emplace_back(
                    s->getId(),
                    s->getName(),
                    s->getType(),
                    s->computeGPA()
                );
            }
        } // ← lock released here automatically (RAII)

        // ── Write phase: no lock needed (working on our own snapshot) ────
        // Simulate some processing time (in real systems: complex formatting)
        std::this_thread::sleep_for(std::chrono::seconds(1));
        // sleep_for pauses THIS thread only. Main thread keeps running.

        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cout << "  [Thread] ❌ Could not open " << filename << " for writing.\n";
            isRunning = false;
            return;
        }

        // Get current timestamp
        auto now = std::time(nullptr);
        char timeBuf[64];
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));

        file << "═══════════════════════════════════════════════════\n";
        file << "         STUDENT GRADE MANAGEMENT REPORT\n";
        file << "         Generated: " << timeBuf << "\n";
        file << "═══════════════════════════════════════════════════\n\n";
        file << "Total Students: " << snapshot.size() << "\n\n";
        file << std::left
             << std::setw(10) << "ID"
             << std::setw(22) << "Name"
             << std::setw(30) << "Type"
             << "GPA\n";
        file << std::string(75, '-') << "\n";

        float totalGPA = 0.0f;
        for (const auto& [id, name, type, gpa] : snapshot) {
            file << std::left
                 << std::setw(10) << id
                 << std::setw(22) << name
                 << std::setw(30) << type
                 << std::fixed << std::setprecision(2) << gpa << "\n";
            totalGPA += gpa;
        }

        file << std::string(75, '-') << "\n";
        if (!snapshot.empty()) {
            file << "Class Average GPA: "
                 << std::fixed << std::setprecision(2)
                 << (totalGPA / snapshot.size()) << "\n";
        }
        file << "═══════════════════════════════════════════════════\n";
        file.close();

        std::cout << "  [Thread] ✅ Report written to '" << filename << "'\n";

        // Signal completion
        isRunning = false;
    }

public:
    // Destructor: ensure thread is joined before object is destroyed
    // Never let a thread outlive its controlling object!
    ~ReportGenerator() {
        if (reportThread.joinable()) {
            reportThread.join();  // wait for thread to finish
        }
    }

    // ─────────────────────────────────────────────────────────────────────
    // Launch report generation on a background thread
    //
    // std::thread constructor: thread(callable, args...)
    // Here we pass a member function + this pointer + arguments.
    //
    // &ReportGenerator::generateReport → pointer to member function
    // this → the object to call it on
    // book, filename → arguments forwarded to the function
    // ─────────────────────────────────────────────────────────────────────
    void launchReport(const GradeBook& book,
                      const std::string& filename = "report.txt") {
        // Prevent launching if already running
        bool expected = false;
        if (!isRunning.compare_exchange_strong(expected, true)) {
            // compare_exchange_strong:
            // → if isRunning == expected (false), sets isRunning = true, returns true
            // → if isRunning != expected (already true), returns false
            std::cout << "  ⚠ Report generation already in progress. Please wait.\n";
            return;
        }

        // Join previous thread if it finished (cleanup)
        if (reportThread.joinable()) {
            reportThread.join();
        }

        // Launch new background thread
        reportThread = std::thread(
            &ReportGenerator::generateReport,  // function
            this,                               // object
            std::ref(book),                     // arg1: reference to GradeBook
            filename                            // arg2: filename string
        );
        // std::ref wraps reference so it can be stored in thread constructor

        std::cout << "  📋 Report generation launched in background thread.\n";
        std::cout << "     You can continue using the menu. Report will appear soon.\n";
    }

    bool running() const { return isRunning.load(); }
};
