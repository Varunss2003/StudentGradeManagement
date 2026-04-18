#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// FILE: Student.h
// TOPIC: Classes, Encapsulation, Inheritance, Virtual Functions, Abstract Class
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 CONCEPT: Abstract Base Class
//   An abstract class is a class that CANNOT be instantiated directly.
//   It acts as a "contract" — any class that inherits from it MUST implement
//   the pure virtual functions.
//
//   Why use it here?
//   → You never want a plain "Student" object. Every student is either
//     Undergraduate (UG) or Postgraduate (PG). The abstract class forces
//     that rule at compile time.
//
// 🔑 CONCEPT: Encapsulation
//   Data (id, name, grades) is private/protected.
//   Only accessible through public methods (getters/setters).
//   This protects data from being modified accidentally from outside.
//
// ─────────────────────────────────────────────────────────────────────────────

#include <string>
#include <map>       // std::map — ordered key-value store
#include <iostream>
#include <iomanip>   // std::setw, std::fixed for formatted output
#include <numeric>   // std::accumulate

// ─────────────────────────────────────────────────────────────────────────────
// 🔑 CONCEPT: std::map<string, float>
//   A map stores key-value pairs in SORTED ORDER by key (alphabetical here).
//   Key   = subject name (string)
//   Value = grade/mark  (float)
//
//   Example:
//     grades["Math"]    = 88.5
//     grades["Physics"] = 76.0
//
//   Internally it's a Red-Black Tree → O(log n) insert/search.
//   Use map when you need sorted keys.
//   Use unordered_map when you just need fast lookup (O(1) average).
// ─────────────────────────────────────────────────────────────────────────────

class Student {
protected:
    // 🔑 protected: accessible by this class AND derived classes (UG, PG)
    //               but NOT accessible from outside (unlike public)
    std::string id;
    std::string name;

    // Subject name → grade mark (e.g., "Math" → 88.5)
    std::map<std::string, float> grades;

public:
    // ─────────────────────────────────────────────────────────────────────
    // Constructor: Initializer List syntax ": id(id), name(name)"
    // This is more efficient than assigning inside the body.
    // It directly constructs the member, rather than default-constructing
    // then assigning.
    // ─────────────────────────────────────────────────────────────────────
    Student(const std::string& id, const std::string& name)
        : id(id), name(name) {}

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 CONCEPT: Virtual Destructor
    //   ALWAYS make the destructor virtual in a base class.
    //   Why? If you delete a derived object through a base pointer,
    //   without virtual destructor → only base destructor runs → memory leak.
    //   With virtual destructor → correct derived destructor runs.
    // ─────────────────────────────────────────────────────────────────────
    virtual ~Student() = default;

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 CONCEPT: Pure Virtual Function  → "= 0"
    //   This makes Student an ABSTRACT CLASS.
    //   Any derived class MUST override this, or it too becomes abstract.
    //
    //   computeGPA() behaves differently for UG vs PG:
    //     UG: simple average of all grades
    //     PG: weighted average (thesis counts more)
    // ─────────────────────────────────────────────────────────────────────
    virtual float computeGPA() const = 0;

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 CONCEPT: Virtual Function (not pure)
    //   Has a default implementation here, but derived classes CAN override.
    //   "virtual" keyword enables RUNTIME POLYMORPHISM:
    //   → The actual method called depends on the OBJECT TYPE, not the
    //     pointer/reference type. This is decided at runtime via vtable.
    // ─────────────────────────────────────────────────────────────────────
    virtual std::string getType() const { return "Student"; }

    // Regular (non-virtual) method — same for all students
    void addGrade(const std::string& subject, float mark) {
        // Validates mark range before storing
        if (mark < 0.0f || mark > 100.0f) {
            std::cout << "  ⚠ Invalid mark. Must be between 0 and 100.\n";
            return;
        }
        grades[subject] = mark;  // map::operator[] inserts if key doesn't exist
        std::cout << "  ✓ Added: " << subject << " = " << mark << "\n";
    }

    // ─────────────────────────────────────────────────────────────────────
    // Display student info — calls virtual computeGPA() and getType()
    // This is POLYMORPHISM in action:
    //   Even if we hold a Student* pointer, calling display() will use
    //   the correct computeGPA() of UGStudent or PGStudent.
    // ─────────────────────────────────────────────────────────────────────
    virtual void display() const {
        std::cout << "\n  ┌─────────────────────────────────────┐\n";
        std::cout << "  │ ID    : " << std::setw(28) << std::left << id      << "│\n";
        std::cout << "  │ Name  : " << std::setw(28) << std::left << name    << "│\n";
        std::cout << "  │ Type  : " << std::setw(28) << std::left << getType()<< "│\n";
        std::cout << "  ├─────────────────────────────────────┤\n";
        std::cout << "  │ Grades:                             │\n";

        if (grades.empty()) {
            std::cout << "  │   (no grades yet)                   │\n";
        } else {
            // Range-based for loop over map → gives sorted-by-key iteration
            for (const auto& [subject, mark] : grades) {
                // structured binding: auto& [key, value] — C++17 feature
                std::cout << "  │   " << std::setw(18) << std::left << subject
                          << ": " << std::fixed << std::setprecision(1)
                          << std::setw(5) << mark << "            │\n";
            }
        }

        std::cout << "  ├─────────────────────────────────────┤\n";
        std::cout << "  │ GPA   : " << std::fixed << std::setprecision(2)
                  << std::setw(28) << std::left << computeGPA() << "│\n";
        std::cout << "  └─────────────────────────────────────┘\n";
    }

    // Getters — read-only access to private/protected data
    const std::string& getId()   const { return id; }
    const std::string& getName() const { return name; }
    const std::map<std::string, float>& getGrades() const { return grades; }
};
