#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// FILE: PGStudent.h
// TOPIC: Inheritance, override, weighted GPA, extra data members
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 CONCEPT: Polymorphism — Different behavior, same interface
//   PGStudent also overrides computeGPA(), but with different logic.
//   A Postgraduate GPA weights the "Thesis" subject at 40%,
//   and splits the remaining 60% across other subjects.
//
//   WHY this matters in C++:
//   If you have a vector<Student*> and call computeGPA() on each element,
//   C++ will automatically dispatch to UGStudent::computeGPA() or
//   PGStudent::computeGPA() — the correct one — at RUNTIME.
//   You don't need to check the type. That's polymorphism.
//
// ─────────────────────────────────────────────────────────────────────────────

#include "Student.h"
#include <numeric>

class PGStudent : public Student {
private:
    std::string researchArea;   // e.g., "Machine Learning"

public:
    PGStudent(const std::string& id, const std::string& name,
              const std::string& research)
        : Student(id, name), researchArea(research) {}

    std::string getType() const override {
        return "Postgraduate [" + researchArea + "]";
    }

    // ─────────────────────────────────────────────────────────────────────
    // 🔑 Weighted GPA for PG Students
    //
    //   Rule:
    //     - If "Thesis" subject exists → weight it at 40%
    //     - Remaining subjects share the 60%
    //     - If no Thesis → fall back to simple average (like UG)
    //
    //   Data flow:
    //     grades (map) → split into thesis + others → weighted sum → GPA
    //
    //   Key map operations used:
    //     grades.find(key)  → returns iterator; grades.end() if not found
    //     iterator->second  → the value
    // ─────────────────────────────────────────────────────────────────────
    float computeGPA() const override {
        if (grades.empty()) return 0.0f;

        // Check if "Thesis" is present in the grades map
        auto it = grades.find("Thesis");
        // 'auto' deduces type: std::map<string,float>::const_iterator

        if (it == grades.end()) {
            // No Thesis subject — simple average (same as UG)
            float total = std::accumulate(
                grades.begin(), grades.end(), 0.0f,
                [](float sum, const std::pair<std::string, float>& e) {
                    return sum + e.second;
                }
            );
            return total / static_cast<float>(grades.size());
        }

        // Thesis found — apply weighting
        float thesisMark = it->second;   // it->second = the grade value

        // Sum all NON-thesis subjects
        float otherTotal = 0.0f;
        int   otherCount = 0;

        for (const auto& [subject, mark] : grades) {
            if (subject != "Thesis") {
                otherTotal += mark;
                otherCount++;
            }
        }

        float thesisComponent = thesisMark * 0.40f;
        float otherComponent  = (otherCount > 0)
                                ? (otherTotal / otherCount) * 0.60f
                                : 0.0f;

        return thesisComponent + otherComponent;
    }

    const std::string& getResearchArea() const { return researchArea; }
};
