#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// FILE: Utils.h
// TOPIC: Helper functions, input validation, namespace, inline functions
// ─────────────────────────────────────────────────────────────────────────────
//
// 🔑 CONCEPT: namespace
//   Namespaces prevent name collisions.
//   If two libraries both define "print()", you'd have a conflict.
//   By putting helpers in "namespace Utils", you call Utils::print().
//   std:: is itself a namespace (the C++ standard library namespace).
//
// 🔑 CONCEPT: inline functions
//   "inline" suggests the compiler replace the function call with the
//   function body directly. Avoids function call overhead for small functions.
//   In header files, non-inline functions would cause "multiple definition"
//   errors if included in multiple .cpp files. inline avoids this.
//
// ─────────────────────────────────────────────────────────────────────────────

#include <string>
#include <iostream>
#include <limits>    // std::numeric_limits
#include <sstream>   // std::istringstream

namespace Utils {

    // ─────────────────────────────────────────────────────────────────────
    // Clear the input buffer after a failed read or leftover newline.
    //
    // std::cin.clear()       → clears the error flag (e.g., after bad input)
    // std::cin.ignore(...)   → discards characters up to (and including) '\n'
    //   numeric_limits<streamsize>::max() = "as many chars as possible"
    // ─────────────────────────────────────────────────────────────────────
    inline void clearInput() {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // ─────────────────────────────────────────────────────────────────────
    // Read a non-empty string from the user with a prompt
    // Loops until the user provides something non-empty
    // ─────────────────────────────────────────────────────────────────────
    inline std::string readString(const std::string& prompt) {
        std::string input;
        while (true) {
            std::cout << prompt;
            std::getline(std::cin, input);  // reads entire line (with spaces)
            if (!input.empty()) return input;
            std::cout << "  ⚠ Input cannot be empty. Try again.\n";
        }
    }

    // ─────────────────────────────────────────────────────────────────────
    // Read an integer in a valid range [min, max]
    // Handles non-numeric input gracefully
    // ─────────────────────────────────────────────────────────────────────
    inline int readInt(const std::string& prompt, int min, int max) {
        int value;
        while (true) {
            std::cout << prompt;
            if (std::cin >> value && value >= min && value <= max) {
                clearInput();  // consume leftover '\n'
                return value;
            }
            std::cout << "  ⚠ Enter a number between " << min << " and " << max << ".\n";
            clearInput();
        }
    }

    // ─────────────────────────────────────────────────────────────────────
    // Read a float in a valid range [min, max]
    // ─────────────────────────────────────────────────────────────────────
    inline float readFloat(const std::string& prompt, float min, float max) {
        float value;
        while (true) {
            std::cout << prompt;
            if (std::cin >> value && value >= min && value <= max) {
                clearInput();
                return value;
            }
            std::cout << "  ⚠ Enter a number between " << min << " and " << max << ".\n";
            clearInput();
        }
    }

    // Print a visual separator line
    inline void separator(char ch = '-', int width = 50) {
        std::cout << "  " << std::string(width, ch) << "\n";
    }

    // Print a section header
    inline void header(const std::string& title) {
        separator('=');
        std::cout << "  " << title << "\n";
        separator('=');
    }
}
