/**
 * PalindromeX — Longest Palindromic Substring Analyzer
 * Case Study No. 30
 *
 * Manacher's Algorithm (C++17)
 * Finds the longest palindromic substring of a string in O(n) time
 * using separate odd (d1) and even (d2) radius arrays.
 *
 * Comparison semantics:
 *   - Case-sensitive ('a' != 'A').
 *   - Operates on std::string bytes, not Unicode code points or graphemes.
 *   - Equal-length maxima return the leftmost occurrence.
 */

#ifndef MANACHER_H
#define MANACHER_H

#include <optional>
#include <string>
#include <vector>

/**
 * Result of running Manacher's Algorithm on an input string.
 *
 * - longestPalindrome : the leftmost longest palindromic substring
 * - startIndex        : 0-based starting index of that substring in the original string
 * - length            : length of the longest palindromic substring
 * - oddRadii (d1)     : d1[i] = radius of the odd-length palindrome centred at i
 *                       (palindrome length = 2 * d1[i] - 1)
 * - evenRadii (d2)    : d2[i] = radius of the even-length palindrome centred
 *                       between positions i-1 and i
 *                       (palindrome length = 2 * d2[i])
 */
struct ManacherResult {
    std::string longestPalindrome;
    int startIndex;
    int length;
    std::vector<int> oddRadii;   // d1
    std::vector<int> evenRadii;  // d2
};

/**
 * One instrumented centre-processing event from the real Manacher loops.
 *
 * Produced only when a non-null trace sink is passed to the overload below.
 * Field meanings follow the algorithm's update order exactly.
 *
 * - pass                  : "odd" (d1) or "even" (d2)
 * - center                : centre index i
 * - mirror                : mirror index if i was inside [l,r]; null otherwise
 * - reusedMirror          : true iff the radius was seeded from a mirror
 * - radiusBefore          : radius after seeding, before the expand loop
 * - radiusAfter           : radius stored into d1[i] / d2[i]
 * - leftBefore/rightBefore: [l,r] before this centre
 * - leftAfter/rightAfter  : [l,r] after any boundary update
 * - expansions            : successful expand-loop iterations
 * - rightBoundaryExtended : true iff r grew for this centre
 */
struct ManacherStep {
    std::string pass;
    int center = 0;
    std::optional<int> mirror;
    bool reusedMirror = false;
    int radiusBefore = 0;
    int radiusAfter = 0;
    int leftBefore = 0;
    int rightBefore = 0;
    int leftAfter = 0;
    int rightAfter = 0;
    int expansions = 0;
    bool rightBoundaryExtended = false;
};

/**
 * Compute the longest palindromic substring of `text` using Manacher's Algorithm.
 *
 * Time complexity  : O(n) — each centre reuses a mirrored radius inside the
 *                    current [l, r] boundary; the right edge advances at most n
 *                    times across a pass, so total expansion work is linear.
 * Space complexity : O(n) — the two radius arrays d1 and d2.
 *
 * Comparisons are case-sensitive and byte-oriented. When several palindromes
 * share the maximum length, the leftmost (smallest start index) is returned.
 *
 * @param text  Input string to analyse
 * @return      ManacherResult with substring, indices, and radius arrays
 */
ManacherResult findLongestPalindromicSubstring(const std::string& text);

/**
 * Same algorithm as findLongestPalindromicSubstring(text), optionally recording
 * a per-centre execution trace from the live odd/even loops.
 *
 * If `outTrace` is null, behaviour and allocations match the single-argument
 * overload (no step storage). If non-null, `outTrace` is cleared and filled
 * with 2*n events for n > 0 (n odd centres, then n even centres), or left
 * empty when n == 0.
 *
 * @param text     Input string to analyse
 * @param outTrace Optional sink for ManacherStep events; may be nullptr
 * @return         ManacherResult identical to the non-tracing overload
 */
ManacherResult findLongestPalindromicSubstring(const std::string& text,
                                              std::vector<ManacherStep>* outTrace);

#endif // MANACHER_H
