#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// FILE: GradeBook.h
// TOPIC: std::vector, std::unordered_map, unique_ptr, polymorphism in containers
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 CONCEPT: std::vector<unique_ptr<Student>>
//   vector    → dynamic array, ordered, allows index access, cache-friendly
//   unique_ptr→ smart pointer — owns the object, auto-deletes when out of scope
//               NO manual "delete" needed. Prevents memory leaks.
//   Student*  → base class pointer — can hold UGStudent* or PGStudent* 
//               This is how we store mixed types in one container.
//
//   Why NOT raw pointers (Student*)?
//   → You'd have to manually delete every object → risk of memory leaks/double-free
//
//   Why NOT store objects directly (vector<Student>)?
//   → Student is abstract (can't instantiate)
//   → Even if not abstract, storing by value causes OBJECT SLICING:
//     the derived parts (UG/PG specific data) get chopped off.
//   → Always use pointers/references for polymorphism.
//
// 🔑 CONCEPT: std::unordered_map<string, Student*>
//   Hash map — average O(1) insert and lookup (vs O(log n) for std::map).
//   Key   = student ID (string)
//   Value = raw observer pointer to the Student (owned by the vector above)
//
//   Why keep a separate unordered_map?
//   → The vector is great for "list all students" (ordered, iterable)
//   → The unordered_map is great for "find student by ID" (instant lookup)
//   → Two data structures serving two different access patterns — common pattern!
//
// ─────────────────────────────────────────────────────────────────────────────

#include "Student.h"
#include "UGStudent.h"
#include "PGStudent.h"

#include <vector>
#include <unordered_map>
#include <memory>     // std::unique_ptr, std::make_unique
#include <algorithm>  // std::find_if, std::sort
#include <iostream>

class GradeBook {
private:
    // Primary storage: ordered list of all students
    // unique_ptr ensures automatic cleanup — no memory leaks
    std::vector<std::unique_ptr<Student>> students;

    // Secondary index: fast lookup by student ID
    // Stores raw (non-owning) pointer — ownership stays with the vector
    std::unordered_map<std::string, Student*> idIndex;

public:
    // ─────────────────────────────────────────────────────────────────────
    // Add an Undergraduate student
    //
    // std::make_unique<UGStudent>(...) — creates a UGStudent on the heap,
    // wraps it in a unique_ptr. Safer than "new UGStudent(...)".
    //
    // Data flow:
    //   1. Create UGStudent on heap via make_unique
    //   2. Store raw pointer in idIndex for fast lookup
    //   3. Move unique_ptr into vector (can't copy unique_ptr, only move)
    // ─────────────────────────────────────────────────────────────────────
    bool addUGStudent(const std::string& id, const std::string& name, int year) {
        if (idIndex.count(id)) {
            // unordered_map::count(key) returns 1 if key exists, 0 otherwise
            std::cout << "  ⚠ Student ID " << id << " already exists.\n";
            return false;
        }

        auto ptr = std::make_unique<UGStudent>(id, name, year);
        idIndex[id] = ptr.get();   // ptr.get() = raw pointer (non-owning)
        students.push_back(std::move(ptr));
        // std::move transfers ownership of ptr to the vector
        // After move, ptr is empty (nullptr) — vector now owns the object

        std::cout << "  ✓ Added UG student: " << name << " (ID: " << id << ")\n";
        return true;
    }

    // ─────────────────────────────────────────────────────────────────────
    // Add a Postgraduate student
    // Same pattern as above — polymorphism allows both to live in same vector
    // ─────────────────────────────────────────────────────────────────────
    bool addPGStudent(const std::string& id, const std::string& name,
                      const std::string& research) {
        if (idIndex.count(id)) {
            std::cout << "  ⚠ Student ID " << id << " already exists.\n";
            return false;
        }

        auto ptr = std::make_unique<PGStudent>(id, name, research);
        idIndex[id] = ptr.get();
        students.push_back(std::move(ptr));

        std::cout << "  ✓ Added PG student: " << name << " (ID: " << id << ")\n";
        return true;
    }

    // ─────────────────────────────────────────────────────────────────────
    // Find student by ID — O(1) average using unordered_map
    //
    // Returns raw pointer (non-owning, for reading/modifying)
    // Returns nullptr if not found — caller must check!
    // ─────────────────────────────────────────────────────────────────────
    Student* findById(const std::string& id) {
        auto it = idIndex.find(id);
        // unordered_map::find returns iterator to element, or end() if missing
        if (it == idIndex.end()) return nullptr;
        return it->second;   // it->second = the Student* value
    }

    // ─────────────────────────────────────────────────────────────────────
    // Find students by name (partial match, case-sensitive)
    //
    // Returns a vector of raw pointers — all matches
    //
    // std::string::find(substr) returns string::npos if not found
    // We iterate ALL students (O(n)) because name is not indexed
    // → Trade-off: no name index to keep code simple
    // ─────────────────────────────────────────────────────────────────────
    std::vector<Student*> findByName(const std::string& name) {
        std::vector<Student*> results;

        for (const auto& s : students) {
            // s is unique_ptr<Student>; s.get() is Student*
            // getName() returns const string&
            if (s->getName().find(name) != std::string::npos) {
                results.push_back(s.get());
            }
        }

        return results;
    }

    // ─────────────────────────────────────────────────────────────────────
    // List all students sorted by GPA (descending)
    //
    // We can't sort the vector<unique_ptr> directly because sorting would
    // need to move unique_ptrs around (expensive + complex).
    //
    // Instead: create a temporary vector of raw pointers, sort that.
    //
    // std::sort with lambda comparator:
    //   [](const Student* a, const Student* b) { ... }
    //   Returns true if a should come BEFORE b
    //   computeGPA() → virtual call → correct UG or PG version runs
    // ─────────────────────────────────────────────────────────────────────
    void listAllByGPA() const {
        if (students.empty()) {
            std::cout << "  (No students enrolled)\n";
            return;
        }

        // Build sortable list of raw pointers
        std::vector<Student*> sorted;
        sorted.reserve(students.size());  // pre-allocate to avoid reallocation
        for (const auto& s : students) {
            sorted.push_back(s.get());
        }

        // Sort descending by GPA
        std::sort(sorted.begin(), sorted.end(),
            [](const Student* a, const Student* b) {
                return a->computeGPA() > b->computeGPA();  // > = descending
            }
        );

        std::cout << "\n  📊 All Students (sorted by GPA, highest first):\n";
        std::cout << "  " << std::string(60, '-') << "\n";
        std::cout << "  " << std::left
                  << std::setw(8)  << "Rank"
                  << std::setw(10) << "ID"
                  << std::setw(22) << "Name"
                  << std::setw(10) << "Type"
                  << "GPA\n";
        std::cout << "  " << std::string(60, '-') << "\n";

        int rank = 1;
        for (Student* s : sorted) {
            // getType() and computeGPA() → virtual dispatch → correct version
            std::string typeShort = (s->getType().find("Under") != std::string::npos)
                                    ? "UG" : "PG";
            std::cout << "  " << std::left
                      << std::setw(8)  << rank++
                      << std::setw(10) << s->getId()
                      << std::setw(22) << s->getName()
                      << std::setw(10) << typeShort
                      << std::fixed << std::setprecision(2)
                      << s->computeGPA() << "\n";
        }
        std::cout << "  " << std::string(60, '-') << "\n";
    }

    // Accessor for the full list — used by ReportGenerator
    const std::vector<std::unique_ptr<Student>>& getStudents() const {
        return students;
    }

    size_t count() const { return students.size(); }
};
