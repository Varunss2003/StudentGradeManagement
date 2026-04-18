#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// FILE: UGStudent.h
// TOPIC: Inheritance, override keyword, computeGPA for Undergrad
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 CONCEPT: Inheritance
//   UGStudent IS-A Student. It inherits all data (id, name, grades) and
//   methods from Student, and adds or overrides specific behavior.
//
//   Syntax: class UGStudent : public Student
//   "public" inheritance means:
//     → public members of Student remain public in UGStudent
//     → protected members remain protected
//
// 🔑 CONCEPT: override keyword (C++11)
//   Writing "override" after a function signature tells the compiler:
//   "I INTEND to override a virtual function from the base class."
//   If you mistype the name or signature, the compiler will ERROR.
//   Without override, you might silently create a NEW function instead.
//   Always use override when overriding virtual functions.
//
// ─────────────────────────────────────────────────────────────────────────────

#include "Student.h"
#include <numeric>   // std::accumulate — sums a range of values

class UGStudent : public Student {
private:
    int enrollmentYear;   // e.g., 2022

public:
    // ─────────────────────────────────────────────────────────────────────
    // Constructor calls base class constructor via initializer list.
    // This is how you pass arguments to the parent constructor.
    // Order: base class first, then own members.
    // ─────────────────────────────────────────────────────────────────────
    UGStudent(const std::string& id, const std::string& name, int year)
        : Student(id, name), enrollmentYear(year) {}

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 Override getType()
    //   When called through a Student* pointer holding a UGStudent object,
    //   this version runs — not Student::getType().
    //   That's runtime polymorphism via vtable.
    // ─────────────────────────────────────────────────────────────────────
    std::string getType() const override {
        return "Undergraduate (" + std::to_string(enrollmentYear) + ")";
    }

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 Override computeGPA() — MUST override because it's pure virtual
    //
    //   UG GPA = simple arithmetic mean of all subject marks
    //   Formula: sum(all marks) / count(subjects)
    //
    //   std::accumulate(begin, end, initial_value)
    //     → starts at 0.0f, adds each value in the range
    //     → range here is over map values, so we use a lambda to extract .second
    //
    //   Lambda syntax: [capture](params) { body }
    //   [](float sum, const std::pair<std::string,float>& p) { return sum + p.second; }
    //   → adds the value (p.second) to the running sum
    // ─────────────────────────────────────────────────────────────────────
    float computeGPA() const override {
        if (grades.empty()) return 0.0f;

        float total = std::accumulate(
            grades.begin(), grades.end(),
            0.0f,
            [](float sum, const std::pair<std::string, float>& entry) {
                return sum + entry.second;  // entry.second = the mark
            }
        );

        return total / static_cast<float>(grades.size());
        // static_cast<float> → explicit type conversion (size() returns size_t/int)
    }

    int getEnrollmentYear() const { return enrollmentYear; }
};
