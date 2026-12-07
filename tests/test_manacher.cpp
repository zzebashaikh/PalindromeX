/**
 * PalindromeX — Unit / edge-case test suite for Manacher's Algorithm
 * Case Study No. 30
 *
 * Covers: empty string, single char, odd/even palindromes, no long
 * palindrome, repeated characters, equal-length ties, radii snapshots,
 * punctuation/digits/whitespace, large input, and an exhaustive
 * brute-force oracle over short strings.
 */

#include "manacher.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

int testsPassed = 0;
int testsFailed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "  PASS  " << name << "\n";
        ++testsPassed;
    } else {
        std::cout << "  FAIL  " << name << "\n";
        ++testsFailed;
    }
}

/** Verify that a claimed substring is indeed a palindrome. */
bool isPalindrome(const std::string& s) {
    const int n = static_cast<int>(s.size());
    for (int i = 0; i < n / 2; ++i) {
        if (s[i] != s[n - 1 - i]) {
            return false;
        }
    }
    return true;
}

/**
 * Brute-force longest palindromic substring (test-only reference).
 * Enumerates every substring, keeps the longest palindrome, and breaks
 * equal-length ties by choosing the leftmost start index.
 */
struct BruteForceResult {
    std::string longestPalindrome;
    int startIndex;
    int length;
};

BruteForceResult bruteForceLongestPalindrome(const std::string& text) {
    const int n = static_cast<int>(text.size());
    if (n == 0) {
        return {"", 0, 0};
    }

    int bestLength = 1;
    int bestStart = 0;

    for (int left = 0; left < n; ++left) {
        for (int right = left; right < n; ++right) {
            bool palindrome = true;
            for (int i = left, j = right; i < j; ++i, --j) {
                if (text[static_cast<std::size_t>(i)] !=
                    text[static_cast<std::size_t>(j)]) {
                    palindrome = false;
                    break;
                }
            }
            if (!palindrome) {
                continue;
            }

            const int length = right - left + 1;
            if (length > bestLength || (length == bestLength && left < bestStart)) {
                bestLength = length;
                bestStart = left;
            }
        }
    }

    return {
        text.substr(static_cast<std::size_t>(bestStart),
                    static_cast<std::size_t>(bestLength)),
        bestStart,
        bestLength};
}

/**
 * Assert that `result` is a valid LPS for `input`.
 * When `expected` is non-empty (or input is empty), require an exact match
 * unless requireExactMatch is false (length-only).
 * When expectedStart >= 0, also require that start index.
 */
void expectLPS(const std::string& input,
               const std::string& expected,
               const std::string& testName,
               bool requireExactMatch = true,
               int expectedStart = -1) {
    const ManacherResult result = findLongestPalindromicSubstring(input);

    const bool lengthOk =
        (result.length == static_cast<int>(result.longestPalindrome.size()));
    const bool indexOk =
        result.startIndex >= 0 &&
        (input.empty()
             ? result.startIndex == 0 && result.length == 0
             : result.startIndex + result.length <= static_cast<int>(input.size()));
    const bool extractOk =
        input.empty()
            ? result.longestPalindrome.empty()
            : (result.longestPalindrome ==
               input.substr(static_cast<std::size_t>(result.startIndex),
                            static_cast<std::size_t>(result.length)));
    const bool palindromeOk = isPalindrome(result.longestPalindrome);
    const bool radiiSizeOk =
        static_cast<int>(result.oddRadii.size()) == static_cast<int>(input.size()) &&
        static_cast<int>(result.evenRadii.size()) == static_cast<int>(input.size());

    bool matchOk = true;
    if (!expected.empty() || input.empty()) {
        if (requireExactMatch) {
            matchOk = (result.longestPalindrome == expected) &&
                      (result.length == static_cast<int>(expected.size()));
            if (matchOk && !expected.empty()) {
                // Leftmost occurrence of the expected LPS content.
                const auto pos = input.find(expected);
                matchOk = (pos != std::string::npos) &&
                          (result.startIndex == static_cast<int>(pos));
            }
        } else {
            matchOk = (result.length == static_cast<int>(expected.size())) &&
                      palindromeOk;
        }
    }

    bool startOk = true;
    if (expectedStart >= 0) {
        startOk = (result.startIndex == expectedStart);
    }

    const bool allOk = lengthOk && indexOk && extractOk && palindromeOk &&
                       radiiSizeOk && matchOk && startOk;

    if (!allOk) {
        std::cout << "         input=\"" << input << "\" expected=\"" << expected
                  << "\" got=\"" << result.longestPalindrome
                  << "\" start=" << result.startIndex
                  << " len=" << result.length << "\n";
    }

    check(allOk, testName);
}

void testEmptyString() {
    expectLPS("", "", "empty string");
}

void testSingleCharacter() {
    expectLPS("a", "a", "single character");
}

void testOddLengthPalindrome() {
    // Leftmost of two length-3 odd palindromes ("bab" at 0, "aba" at 1).
    expectLPS("babad", "bab", "odd-length palindrome (babad)", true, 0);

    expectLPS("racecar", "racecar", "odd-length full-string palindrome");
    expectLPS("xyzaba", "aba", "odd-length embedded palindrome");
}

void testEvenLengthPalindrome() {
    expectLPS("cbbd", "bb", "even-length palindrome (cbbd)");
    expectLPS("abba", "abba", "even-length full-string palindrome");
    expectLPS("xyabba", "abba", "even-length embedded palindrome");
}

void testTwoCharacterCases() {
    expectLPS("aa", "aa", "two equal characters");
    expectLPS("ab", "a", "two unequal characters (leftmost length-1)", true, 0);
}

void testAdditionalEdgeCases() {
    expectLPS("zzaabb", "zz", "leftmost even-length tie (zzaabb)", true, 0);
    expectLPS("cbba", "bb", "LPS near end (cbba)", true, 1);
    // "xx" has length 2 but "aba" has length 3 — longest wins (not a length tie).
    expectLPS("xxaba", "aba", "longer odd beats shorter even (xxaba)", true, 2);
    expectLPS("12321", "12321", "numeric palindrome");
    expectLPS("a!a", "a!a", "punctuation inside palindrome");
    expectLPS("a ba", "a", "whitespace breaks spanning palindrome", true, 0);
    expectLPS("abababa", "abababa", "alternating mirror-stress pattern");
}

void testNoLongPalindrome() {
    // Distinct characters: every single char is a trivial palindrome of length 1.
    // Leftmost is at index 0.
    expectLPS("abcdef", "a", "no palindrome longer than one character");
}

void testRepeatedCharacters() {
    expectLPS("aaaa", "aaaa", "all identical characters");
    expectLPS("aaabaaa", "aaabaaa", "repeated characters with centre");
}

void testMultipleEqualMaxLength() {
    // "abacaba" — whole string is a palindrome of length 7.
    expectLPS("abacaba", "abacaba", "multiple nested palindromes");

    // "aaabbbaaa" has several long palindromes; whole string works.
    expectLPS("aaabbbaaa", "aaabbbaaa", "symmetric repeated blocks");

    // Two disjoint length-3 odd palindromes: "aba" and "cdc".
    // Leftmost ("aba") should be preferred.
    expectLPS("abaxcdc", "aba", "leftmost of equal-length maxima");
}

void testMixedCases() {
    expectLPS("A", "A", "uppercase single character");
    expectLPS("AaA", "AaA", "mixed-case odd palindrome");
    // Case-sensitive: 'b' != 'B', so "abBA" has no palindrome longer than 1.
    expectLPS("abBA", "a", "mixed-case rejects unequal case (abBA)");
    // True mixed-case even palindrome: "aBBa".
    expectLPS("aBBa", "aBBa", "mixed-case even palindrome (aBBa)");
}

void testLargeInput() {
    // Build a large string: 50 000 'a's, then "xyz", then 50 000 'a's.
    // The whole string is NOT a palindrome, but the longest is the block of a's
    // of length 50 000 on either side — we take the leftmost.
    const int block = 50000;
    std::string large(static_cast<std::size_t>(block), 'a');
    large += "xyz";
    large += std::string(static_cast<std::size_t>(block), 'a');

    const ManacherResult result = findLongestPalindromicSubstring(large);

    const bool lengthOk = (result.length == block);
    const bool palindromeOk = isPalindrome(result.longestPalindrome);
    const bool radiiOk =
        static_cast<int>(result.oddRadii.size()) == static_cast<int>(large.size()) &&
        static_cast<int>(result.evenRadii.size()) == static_cast<int>(large.size());
    // Leftmost block of a's starts at 0.
    const bool startOk = (result.startIndex == 0);

    check(lengthOk && palindromeOk && radiiOk && startOk, "large input (~100k chars)");
}

void testRadiiConsistency() {
    // For "aba": d1 should be [1, 2, 1], d2 should be [0, 0, 0]
    const ManacherResult r1 = findLongestPalindromicSubstring("aba");
    check(r1.oddRadii.size() == 3 &&
              r1.oddRadii[0] == 1 && r1.oddRadii[1] == 2 && r1.oddRadii[2] == 1 &&
              r1.evenRadii[0] == 0 && r1.evenRadii[1] == 0 && r1.evenRadii[2] == 0,
          "radii consistency for \"aba\"");

    // For "abba": d1 = [1, 1, 1, 1], d2 at centre between indices 1 and 2 → d2[2] = 2
    const ManacherResult r2 = findLongestPalindromicSubstring("abba");
    check(r2.evenRadii.size() == 4 && r2.evenRadii[2] == 2 &&
              r2.longestPalindrome == "abba" && r2.length == 4,
          "radii consistency for \"abba\"");

    // Full snapshot for "aaaa".
    const ManacherResult r3 = findLongestPalindromicSubstring("aaaa");
    const bool d1Ok = r3.oddRadii.size() == 4 &&
                      r3.oddRadii[0] == 1 && r3.oddRadii[1] == 2 &&
                      r3.oddRadii[2] == 2 && r3.oddRadii[3] == 1;
    const bool d2Ok = r3.evenRadii.size() == 4 &&
                      r3.evenRadii[0] == 0 && r3.evenRadii[1] == 1 &&
                      r3.evenRadii[2] == 2 && r3.evenRadii[3] == 1;
    const bool lpsOk = r3.longestPalindrome == "aaaa" && r3.length == 4 &&
                       r3.startIndex == 0;
    check(d1Ok && d2Ok && lpsOk, "full radii snapshot for \"aaaa\"");
}

/**
 * Exhaustively compare Manacher against the brute-force oracle for every
 * string of length 0..10 over alphabet {a, b, c}.
 */
void testBruteForceOracle() {
    const std::string alphabet = "abc";
    const int maxLength = 10;
    long long compared = 0;
    long long mismatches = 0;

    auto compareOne = [&](const std::string& input) {
        const ManacherResult manacher = findLongestPalindromicSubstring(input);
        const BruteForceResult brute = bruteForceLongestPalindrome(input);
        ++compared;

        const bool ok =
            manacher.length == brute.length &&
            manacher.startIndex == brute.startIndex &&
            manacher.longestPalindrome == brute.longestPalindrome;

        if (!ok) {
            ++mismatches;
            if (mismatches <= 5) {
                std::cout << "         oracle mismatch input=\"" << input
                          << "\" manacher=\"" << manacher.longestPalindrome
                          << "\"@" << manacher.startIndex
                          << " brute=\"" << brute.longestPalindrome
                          << "\"@" << brute.startIndex << "\n";
            }
        }
    };

    compareOne("");  // length 0

    // Digit-counter generation for lengths 1..maxLength.
    for (int length = 1; length <= maxLength; ++length) {
        std::vector<int> digits(static_cast<std::size_t>(length), 0);
        const int radix = static_cast<int>(alphabet.size());

        while (true) {
            std::string input;
            input.reserve(static_cast<std::size_t>(length));
            for (int d : digits) {
                input.push_back(alphabet[static_cast<std::size_t>(d)]);
            }
            compareOne(input);

            // Increment base-|alphabet| counter.
            int pos = length - 1;
            while (pos >= 0) {
                ++digits[static_cast<std::size_t>(pos)];
                if (digits[static_cast<std::size_t>(pos)] < radix) {
                    break;
                }
                digits[static_cast<std::size_t>(pos)] = 0;
                --pos;
            }
            if (pos < 0) {
                break;
            }
        }
    }

    check(mismatches == 0,
          "brute-force oracle (all strings len 0..10 over {a,b,c}, " +
              std::to_string(compared) + " cases)");
}

/**
 * Validate an instrumented trace against the final radius arrays.
 * Expects n odd events (centres 0..n-1) followed by n even events.
 */
bool validateTrace(const std::string& input,
                   const ManacherResult& result,
                   const std::vector<ManacherStep>& steps) {
    const int n = static_cast<int>(input.size());

    if (n == 0) {
        return steps.empty() && result.oddRadii.empty() && result.evenRadii.empty();
    }

    if (static_cast<int>(steps.size()) != 2 * n) {
        return false;
    }

    for (int i = 0; i < n; ++i) {
        const ManacherStep& odd = steps[static_cast<std::size_t>(i)];
        if (odd.pass != "odd" || odd.center != i) {
            return false;
        }
        if (odd.radiusAfter != result.oddRadii[static_cast<std::size_t>(i)]) {
            return false;
        }
        if (odd.reusedMirror != odd.mirror.has_value()) {
            return false;
        }
        if (odd.radiusAfter < odd.radiusBefore) {
            return false;
        }
        if (odd.expansions != odd.radiusAfter - odd.radiusBefore) {
            return false;
        }
        // Outside [l,r]: no mirror; odd seed radius is 1.
        if (!odd.reusedMirror && odd.radiusBefore != 1) {
            return false;
        }
    }

    for (int i = 0; i < n; ++i) {
        const ManacherStep& even = steps[static_cast<std::size_t>(n + i)];
        if (even.pass != "even" || even.center != i) {
            return false;
        }
        if (even.radiusAfter != result.evenRadii[static_cast<std::size_t>(i)]) {
            return false;
        }
        if (even.reusedMirror != even.mirror.has_value()) {
            return false;
        }
        if (even.radiusAfter < even.radiusBefore) {
            return false;
        }
        if (even.expansions != even.radiusAfter - even.radiusBefore) {
            return false;
        }
        // Outside [l,r]: no mirror; even seed radius is 0.
        if (!even.reusedMirror && even.radiusBefore != 0) {
            return false;
        }
    }

    return true;
}

void testTraceDisabled() {
    // Single-argument API must not require a trace sink.
    const ManacherResult a = findLongestPalindromicSubstring("abba");
    const ManacherResult b = findLongestPalindromicSubstring("abba", nullptr);
    check(a.longestPalindrome == b.longestPalindrome &&
              a.startIndex == b.startIndex && a.length == b.length &&
              a.oddRadii == b.oddRadii && a.evenRadii == b.evenRadii,
          "trace-disabled overload matches original API");
}

void testTraceEnabledCases() {
    const std::vector<std::string> cases = {
        "",
        "a",
        "aa",
        "ab",
        "aba",
        "abba",
        "racecar",
        "babad",
        "zzaabb",  // even-length leftmost tie
        "abaxcdc", // odd-length leftmost tie
    };

    bool allOk = true;
    for (const std::string& input : cases) {
        std::vector<ManacherStep> steps;
        const ManacherResult traced =
            findLongestPalindromicSubstring(input, &steps);
        const ManacherResult plain = findLongestPalindromicSubstring(input);

        const bool resultMatch =
            traced.longestPalindrome == plain.longestPalindrome &&
            traced.startIndex == plain.startIndex &&
            traced.length == plain.length &&
            traced.oddRadii == plain.oddRadii &&
            traced.evenRadii == plain.evenRadii;

        const bool traceOk = validateTrace(input, traced, steps);
        if (!resultMatch || !traceOk) {
            allOk = false;
            std::cout << "         trace failure on input=\"" << input << "\"\n";
        }
    }

    check(allOk, "trace-enabled results + radii agree (empty/single/odd/even/ties)");
}

void testTraceSemanticsAbba() {
    std::vector<ManacherStep> steps;
    const ManacherResult result = findLongestPalindromicSubstring("abba", &steps);

    // n=4 → 4 odd + 4 even events; LPS from even centre i=2 with d2=2.
    const bool sizeOk = steps.size() == 8;
    const bool lpsOk =
        result.longestPalindrome == "abba" && result.startIndex == 0 &&
        result.length == 4 && result.evenRadii[2] == 2;

    // Even centre 0: outside window, radius stays 0, no mirror.
    const ManacherStep& e0 = steps[4];
    const bool e0Ok = e0.pass == "even" && e0.center == 0 && !e0.reusedMirror &&
                      !e0.mirror.has_value() && e0.radiusBefore == 0 &&
                      e0.radiusAfter == 0 && e0.expansions == 0;

    // Even centre 2: expands to radius 2 and extends the right boundary.
    const ManacherStep& e2 = steps[6];
    const bool e2Ok = e2.pass == "even" && e2.center == 2 && e2.radiusAfter == 2 &&
                      e2.expansions == 2 && e2.rightBoundaryExtended &&
                      e2.leftAfter == 0 && e2.rightAfter == 3;

    check(sizeOk && lpsOk && e0Ok && e2Ok, "trace semantics for \"abba\"");
}

void testTraceSemanticsRacecar() {
    std::vector<ManacherStep> steps;
    const ManacherResult result =
        findLongestPalindromicSubstring("racecar", &steps);

    const bool sizeOk = steps.size() == 14;
    const bool lpsOk =
        result.longestPalindrome == "racecar" && result.length == 7 &&
        result.oddRadii[3] == 4;

    // Odd centre 3 ('e'): should reach full-string radius 4.
    const ManacherStep& o3 = steps[3];
    const bool o3Ok = o3.pass == "odd" && o3.center == 3 && o3.radiusAfter == 4 &&
                      o3.rightBoundaryExtended && o3.leftAfter == 0 &&
                      o3.rightAfter == 6;

    // Even pass should never find a positive even palindrome here.
    bool evenAllZero = true;
    for (int i = 0; i < 7; ++i) {
        if (result.evenRadii[static_cast<std::size_t>(i)] != 0) {
            evenAllZero = false;
        }
        const ManacherStep& ev = steps[static_cast<std::size_t>(7 + i)];
        if (ev.radiusAfter != 0) {
            evenAllZero = false;
        }
    }

    check(sizeOk && lpsOk && o3Ok && evenAllZero, "trace semantics for \"racecar\"");
}

}  // namespace

int main() {
    std::cout << "PalindromeX — Manacher's Algorithm Test Suite\n";
    std::cout << "==============================================\n\n";

    std::cout << "[Boundary]\n";
    testEmptyString();
    testSingleCharacter();
    testTwoCharacterCases();

    std::cout << "\n[Odd-length]\n";
    testOddLengthPalindrome();

    std::cout << "\n[Even-length]\n";
    testEvenLengthPalindrome();

    std::cout << "\n[Additional edge cases]\n";
    testAdditionalEdgeCases();

    std::cout << "\n[No long palindrome]\n";
    testNoLongPalindrome();

    std::cout << "\n[Repeated characters]\n";
    testRepeatedCharacters();

    std::cout << "\n[Equal-length ties]\n";
    testMultipleEqualMaxLength();

    std::cout << "\n[Mixed case]\n";
    testMixedCases();

    std::cout << "\n[Radii consistency]\n";
    testRadiiConsistency();

    std::cout << "\n[Large input]\n";
    testLargeInput();

    std::cout << "\n[Brute-force oracle]\n";
    testBruteForceOracle();

    std::cout << "\n[Execution trace]\n";
    testTraceDisabled();
    testTraceEnabledCases();
    testTraceSemanticsAbba();
    testTraceSemanticsRacecar();

    std::cout << "\n==============================================\n";
    std::cout << "Passed: " << testsPassed << "\n";
    std::cout << "Failed: " << testsFailed << "\n";

    return testsFailed == 0 ? 0 : 1;
}
