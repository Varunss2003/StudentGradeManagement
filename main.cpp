// ─────────────────────────────────────────────────────────────────────────────
// FILE: main.cpp
// TOPIC: Program entry, menu loop, tying all concepts together
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 DATA FLOW OVERVIEW (read this before diving in)
//
//   main() creates:
//     ├── GradeBook        → stores all Student objects
//     └── ReportGenerator  → can spawn a background thread
//
//   User selects menu option:
//     ├── Add Student     → GradeBook::addUGStudent / addPGStudent
//     │                     → creates UGStudent/PGStudent on heap
//     │                     → stored in vector + unordered_map
//     │
//     ├── Add Grade       → GradeBook::findById (O(1) via unordered_map)
//     │                     → Student::addGrade → grades map updated
//     │
//     ├── View Student    → Student::display()
//     │                     → calls virtual computeGPA() → UG or PG version
//     │
//     ├── List All        → GradeBook::listAllByGPA
//     │                     → sorts raw pointer vector by GPA
//     │                     → virtual dispatch per student
//     │
//     └── Generate Report → ReportGenerator::launchReport
//                           → spawns std::thread
//                           → thread locks mutex, snapshots data, writes file
//                           → main thread continues while file is written
//
// ─────────────────────────────────────────────────────────────────────────────

#include "GradeBook.h"
#include "ReportGenerator.h"
#include "Utils.h"
#include <iostream>

// ─────────────────────────────────────────────────────────────────────────────
// Forward declarations of menu handler functions
// (Defined below main — keeps main() clean and readable)
// ─────────────────────────────────────────────────────────────────────────────
void menuAddStudent(GradeBook& book);
void menuAddGrade(GradeBook& book);
void menuViewStudent(GradeBook& book);
void menuSearchByName(GradeBook& book);
void printMenu();

// ─────────────────────────────────────────────────────────────────────────────
// main() — Program entry point
//
// int main() returns int to the OS:
//   0   = success
//   non-zero = error (convention)
// ─────────────────────────────────────────────────────────────────────────────
int main() {
    // Stack-allocated objects — destructors run automatically when main() ends
    GradeBook book;
    ReportGenerator reporter;

    std::cout << "\n";
    Utils::header("🎓 Student Grade Management System");
    std::cout << "  C++ Learning Project — OOP + STL + Threading\n";
    Utils::separator();

    // ─────────────────────────────────────────────────────────────────────
    // Pre-load some sample data so you can explore immediately
    // Demonstrates polymorphism: both UG and PG stored in same GradeBook
    // ─────────────────────────────────────────────────────────────────────
    std::cout << "\n  Loading sample data...\n";
    book.addUGStudent("UG001", "Alice Chen", 2022);
    book.addUGStudent("UG002", "Bob Martin", 2021);
    book.addPGStudent("PG001", "Carol Davis", "Computer Vision");
    book.addPGStudent("PG002", "David Kumar", "Distributed Systems");

    // Add grades to each student
    if (auto* s = book.findById("UG001")) {
        s->addGrade("Math",    92.0f);
        s->addGrade("Physics", 85.0f);
        s->addGrade("C++",     95.0f);
    }
    if (auto* s = book.findById("UG002")) {
        s->addGrade("Math",    74.0f);
        s->addGrade("Physics", 68.0f);
        s->addGrade("C++",     80.0f);
    }
    if (auto* s = book.findById("PG001")) {
        s->addGrade("Thesis",         88.0f);   // 40% weight for PG
        s->addGrade("Advanced Maths", 91.0f);
        s->addGrade("Research Methods", 87.0f);
    }
    if (auto* s = book.findById("PG002")) {
        s->addGrade("Thesis",        79.0f);
        s->addGrade("Algorithms",    83.0f);
        s->addGrade("System Design", 90.0f);
    }

    std::cout << "  Sample data loaded. " << book.count() << " students enrolled.\n\n";

    // ─────────────────────────────────────────────────────────────────────
    // Main event loop — keeps running until user exits
    //
    // 🔑 CONCEPT: Loop + switch
    //   The classic "run forever until quit" pattern.
    //   switch(choice) dispatches to the right handler.
    // ─────────────────────────────────────────────────────────────────────
    bool running = true;
    while (running) {
        printMenu();
        int choice = Utils::readInt("  Enter choice: ", 1, 8);

        switch (choice) {
            case 1:
                menuAddStudent(book);
                break;
            case 2:
                menuAddGrade(book);
                break;
            case 3:
                menuViewStudent(book);
                break;
            case 4:
                menuSearchByName(book);
                break;
            case 5:
                book.listAllByGPA();
                break;
            case 6:
                reporter.launchReport(book);
                break;
            case 7: {
                // ── Polymorphism demo ────────────────────────────────────
                // Iterating vector<unique_ptr<Student>>
                // Each s->display() → virtual dispatch → correct UG or PG display
                std::cout << "\n";
                Utils::header("📋 All Student Details");
                for (const auto& s : book.getStudents()) {
                    s->display();
                    // s is unique_ptr<Student>
                    // s->display() calls virtual display() via vtable
                }
                break;
            }
            case 8:
                std::cout << "\n  👋 Exiting. Goodbye!\n";
                running = false;
                break;
        }
        std::cout << "\n";
    }

    // GradeBook destructor → vector destructor → each unique_ptr destructor
    // → each Student object is properly deleted → no memory leak
    return 0;
}

// ─────────────────────────────────────────────────────────────────────────────
// MENU HANDLERS — Each isolated as its own function (Single Responsibility)
// ─────────────────────────────────────────────────────────────────────────────

void printMenu() {
    Utils::separator('-', 45);
    std::cout << "  📌 MENU\n";
    Utils::separator('-', 45);
    std::cout << "  1. Add Student (UG or PG)\n";
    std::cout << "  2. Add/Update Grade for Student\n";
    std::cout << "  3. View Student by ID\n";
    std::cout << "  4. Search Student by Name\n";
    std::cout << "  5. List All (sorted by GPA)\n";
    std::cout << "  6. Generate Report (background thread)\n";
    std::cout << "  7. Show All Details\n";
    std::cout << "  8. Exit\n";
    Utils::separator('-', 45);
}

void menuAddStudent(GradeBook& book) {
    Utils::header("➕ Add Student");

    std::cout << "  Type: 1=Undergraduate, 2=Postgraduate\n";
    int type = Utils::readInt("  Choice: ", 1, 2);

    std::string id   = Utils::readString("  Student ID  : ");
    std::string name = Utils::readString("  Full Name   : ");

    if (type == 1) {
        int year = Utils::readInt("  Enrollment Year (e.g. 2022): ", 2000, 2030);
        book.addUGStudent(id, name, year);
    } else {
        std::string research = Utils::readString("  Research Area: ");
        book.addPGStudent(id, name, research);
    }
}

void menuAddGrade(GradeBook& book) {
    Utils::header("📝 Add / Update Grade");

    std::string id = Utils::readString("  Student ID: ");

    // findById → O(1) unordered_map lookup
    Student* s = book.findById(id);
    if (!s) {
        std::cout << "  ❌ Student not found: " << id << "\n";
        return;
    }

    std::cout << "  Found: " << s->getName() << " (" << s->getType() << ")\n";

    // Add multiple grades in one session
    while (true) {
        std::string subject = Utils::readString("  Subject name (or 'done' to finish): ");
        if (subject == "done") break;

        float mark = Utils::readFloat("  Mark (0-100): ", 0.0f, 100.0f);
        s->addGrade(subject, mark);

        std::cout << "  Updated GPA: " << std::fixed << std::setprecision(2)
                  << s->computeGPA() << "\n";
        // computeGPA() → virtual → correct UG or PG formula runs
    }
}

void menuViewStudent(GradeBook& book) {
    Utils::header("🔍 View Student by ID");

    std::string id = Utils::readString("  Student ID: ");
    Student* s = book.findById(id);

    if (!s) {
        std::cout << "  ❌ No student found with ID: " << id << "\n";
        return;
    }

    s->display();
    // display() is virtual → correct version runs
    // computeGPA() inside display() is also virtual → correct GPA formula
}

void menuSearchByName(GradeBook& book) {
    Utils::header("🔎 Search by Name");

    std::string query = Utils::readString("  Enter name (or part of name): ");

    // findByName returns vector<Student*> — all partial matches
    std::vector<Student*> results = book.findByName(query);

    if (results.empty()) {
        std::cout << "  No students found matching: " << query << "\n";
        return;
    }

    std::cout << "  Found " << results.size() << " result(s):\n";
    for (Student* s : results) {
        std::cout << "  → [" << s->getId() << "] "
                  << s->getName() << " | "
                  << s->getType() << " | GPA: "
                  << std::fixed << std::setprecision(2) << s->computeGPA() << "\n";
    }
}
