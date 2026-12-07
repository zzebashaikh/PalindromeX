/**
 * PalindromeX — Longest Palindromic Substring Analyzer
 * Case Study No. 30
 *
 * Simple command-line driver for Manacher's Algorithm.
 * Reads a string from standard input (or from argv[1]) and prints
 * the longest palindromic substring together with supporting data.
 */

#include "manacher.h"

#include <iostream>
#include <string>

static void printResult(const std::string& input, const ManacherResult& result) {
    std::cout << "Input string       : \"" << input << "\"\n";
    std::cout << "Longest palindrome : \"" << result.longestPalindrome << "\"\n";
    std::cout << "Start index        : " << result.startIndex << "\n";
    std::cout << "Length             : " << result.length << "\n";

    std::cout << "Odd radii  (d1)    : [";
    for (std::size_t i = 0; i < result.oddRadii.size(); ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        std::cout << result.oddRadii[i];
    }
    std::cout << "]\n";

    std::cout << "Even radii (d2)    : [";
    for (std::size_t i = 0; i < result.evenRadii.size(); ++i) {
        if (i > 0) {
            std::cout << ", ";
        }
        std::cout << result.evenRadii[i];
    }
    std::cout << "]\n";
}

int main(int argc, char* argv[]) {
    std::string input;

    if (argc >= 2) {
        // Concatenate all arguments so phrases with spaces work when quoted.
        input = argv[1];
        for (int i = 2; i < argc; ++i) {
            input += ' ';
            input += argv[i];
        }
    } else {
        std::cout << "Enter a string: ";
        if (!std::getline(std::cin, input)) {
            return 1;
        }
    }

    const ManacherResult result = findLongestPalindromicSubstring(input);
    printResult(input, result);

    return 0;
}
