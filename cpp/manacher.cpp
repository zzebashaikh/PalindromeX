/**
 * PalindromeX — Longest Palindromic Substring Analyzer
 * Case Study No. 30
 *
 * Implementation of Manacher's Algorithm with separate odd/even radius arrays.
 *
 * Core idea
 * ---------
 * Instead of expanding around every centre from scratch (O(n^2) worst case),
 * Manacher's Algorithm maintains a known "rightmost" palindrome boundary [l, r]
 * and reuses mirrored radius information for centres that fall inside that
 * boundary. Each character is examined at most a constant number of times
 * beyond the mirrored copy, yielding overall O(n) time.
 *
 * Two independent passes are performed:
 *   d1 — odd-length palindromes  (centre is a single character)
 *   d2 — even-length palindromes (centre is between two characters)
 *
 * Optional educational tracing (Phase 3.4) records one ManacherStep per centre
 * from these same loops. Tracing does not alter radius or LPS results.
 */

#include "manacher.h"

#include <algorithm>
#include <cassert>
#include <cstddef>

ManacherResult findLongestPalindromicSubstring(const std::string& text) {
    return findLongestPalindromicSubstring(text, nullptr);
}

ManacherResult findLongestPalindromicSubstring(const std::string& text,
                                              std::vector<ManacherStep>* outTrace) {
    const int n = static_cast<int>(text.size());
    const bool tracing = (outTrace != nullptr);

    if (tracing) {
        outTrace->clear();
        if (n > 0) {
            outTrace->reserve(static_cast<std::size_t>(2 * n));
        }
    }

    ManacherResult result;
    result.startIndex = 0;
    result.length = 0;
    result.oddRadii.assign(n, 0);
    result.evenRadii.assign(n, 0);

    // Empty string: nothing to analyse (and no centres to trace).
    if (n == 0) {
        result.longestPalindrome = "";
        assert(result.startIndex >= 0);
        assert(result.startIndex + result.length <= n);
        return result;
    }

    // ------------------------------------------------------------------
    // Pass 1: Odd-length palindromes  →  fill d1 (oddRadii)
    //
    // d1[i] is the largest k such that text[i-k+1 .. i+k-1] is a palindrome.
    // Equivalently, the palindrome centred at i has length 2*d1[i]-1.
    //
    // Mirror reuse:
    //   Let [l, r] be the rightmost palindrome discovered so far.
    //   For a new centre i inside [l, r], its mirror is j = l + r - i.
    //   We initialise the expansion radius to min(d1[j], r - i + 1) and
    //   only expand further if the mirrored bound was not tight.
    // ------------------------------------------------------------------
    {
        int left = 0;
        int right = -1;  // current rightmost odd palindrome covers [left, right]

        for (int i = 0; i < n; ++i) {
            const int leftBefore = left;
            const int rightBefore = right;

            // Seed radius from the mirror when i is inside the known boundary.
            int radius = 1;
            bool reusedMirror = false;
            std::optional<int> mirrorIndex;

            if (i <= right) {
                const int mirror = left + right - i;
                assert(mirror >= 0 && mirror < n);
                mirrorIndex = mirror;
                reusedMirror = true;
                radius = std::min(result.oddRadii[mirror], right - i + 1);
            }

            const int radiusBefore = radius;
            int expansions = 0;

            // Expand while characters match (and stay in bounds).
            while (i - radius >= 0 && i + radius < n &&
                   text[i - radius] == text[i + radius]) {
                ++radius;
                ++expansions;
            }

            result.oddRadii[i] = radius;

            // Update the rightmost boundary if this palindrome extends further.
            // After the while loop, radius is one past the last matching offset,
            // so the actual covered range is [i-(radius-1), i+(radius-1)].
            const int coveredRight = i + radius - 1;
            bool rightBoundaryExtended = false;
            if (coveredRight > right) {
                left = i - (radius - 1);
                right = coveredRight;
                rightBoundaryExtended = true;
            }

            if (tracing) {
                ManacherStep step;
                step.pass = "odd";
                step.center = i;
                step.mirror = mirrorIndex;
                step.reusedMirror = reusedMirror;
                step.radiusBefore = radiusBefore;
                step.radiusAfter = radius;
                step.leftBefore = leftBefore;
                step.rightBefore = rightBefore;
                step.leftAfter = left;
                step.rightAfter = right;
                step.expansions = expansions;
                step.rightBoundaryExtended = rightBoundaryExtended;
                outTrace->push_back(std::move(step));
            }
        }
    }

    // ------------------------------------------------------------------
    // Pass 2: Even-length palindromes  →  fill d2 (evenRadii)
    //
    // d2[i] is the largest k such that text[i-k .. i+k-1] is a palindrome.
    // The centre sits between indices (i-1) and i; length = 2*d2[i].
    // When d2[i] == 0 there is no even palindrome at that centre.
    // ------------------------------------------------------------------
    {
        int left = 0;
        int right = -1;  // current rightmost even palindrome covers [left, right]

        for (int i = 0; i < n; ++i) {
            const int leftBefore = left;
            const int rightBefore = right;

            // Seed radius from the mirror when i is inside the known boundary.
            // Outside the window the initial radius remains 0 (no mirror).
            int radius = 0;
            bool reusedMirror = false;
            std::optional<int> mirrorIndex;

            if (i <= right) {
                // Mirror of centre i with respect to [left, right].
                // For even centres the mirror index is left + right - i + 1.
                const int mirror = left + right - i + 1;
                assert(mirror >= 0 && mirror < n);
                mirrorIndex = mirror;
                reusedMirror = true;
                radius = std::min(result.evenRadii[mirror], right - i + 1);
            }

            const int radiusBefore = radius;
            int expansions = 0;

            // Expand outward: compare text[i-radius-1] with text[i+radius].
            while (i - radius - 1 >= 0 && i + radius < n &&
                   text[i - radius - 1] == text[i + radius]) {
                ++radius;
                ++expansions;
            }

            result.evenRadii[i] = radius;

            // Update the rightmost boundary.
            // Covered range is [i-radius, i+radius-1].
            bool rightBoundaryExtended = false;
            if (radius > 0) {
                const int coveredRight = i + radius - 1;
                if (coveredRight > right) {
                    left = i - radius;
                    right = coveredRight;
                    rightBoundaryExtended = true;
                }
            }

            if (tracing) {
                ManacherStep step;
                step.pass = "even";
                step.center = i;
                step.mirror = mirrorIndex;
                step.reusedMirror = reusedMirror;
                step.radiusBefore = radiusBefore;
                step.radiusAfter = radius;
                step.leftBefore = leftBefore;
                step.rightBefore = rightBefore;
                step.leftAfter = left;
                step.rightAfter = right;
                step.expansions = expansions;
                step.rightBoundaryExtended = rightBoundaryExtended;
                outTrace->push_back(std::move(step));
            }
        }
    }

    // ------------------------------------------------------------------
    // Scan both radius arrays to locate the longest palindrome.
    // When several have the same maximum length, keep the leftmost one
    // (smallest start index).
    // ------------------------------------------------------------------
    int bestLength = 0;
    int bestStart = 0;

    for (int i = 0; i < n; ++i) {
        // Odd-length candidate centred at i.
        const int oddLen = 2 * result.oddRadii[i] - 1;
        const int oddStart = i - result.oddRadii[i] + 1;
        if (oddLen > bestLength || (oddLen == bestLength && oddStart < bestStart)) {
            bestLength = oddLen;
            bestStart = oddStart;
        }

        // Even-length candidate centred between i-1 and i.
        const int evenLen = 2 * result.evenRadii[i];
        if (evenLen > 0) {
            const int evenStart = i - result.evenRadii[i];
            if (evenLen > bestLength || (evenLen == bestLength && evenStart < bestStart)) {
                bestLength = evenLen;
                bestStart = evenStart;
            }
        }
    }

    result.startIndex = bestStart;
    result.length = bestLength;
    result.longestPalindrome = text.substr(
        static_cast<std::size_t>(bestStart),
        static_cast<std::size_t>(bestLength));

    assert(result.startIndex >= 0);
    assert(result.startIndex + result.length <= n);

    return result;
}
