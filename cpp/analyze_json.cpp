/**
 * PalindromeX — JSON analysis driver (Phase 3.1 / 3.4)
 * Case Study No. 30
 *
 * Reads one input string from stdin, invokes the existing Manacher
 * implementation (findLongestPalindromicSubstring), and writes a single
 * JSON object to stdout. No algorithm logic lives here.
 *
 * Usage:
 *   ./analyze_json           # compact JSON (no steps)
 *   ./analyze_json --trace   # include "steps" from the instrumented loops
 */

#include "manacher.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

/** Escape a string for use inside a JSON string literal. */
std::string jsonEscape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);

    for (unsigned char ch : value) {
        switch (ch) {
            case '\"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (ch < 0x20) {
                    // Other control characters → \u00XX
                    static const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[(ch >> 4) & 0x0F];
                    out += hex[ch & 0x0F];
                } else {
                    out += static_cast<char>(ch);
                }
                break;
        }
    }

    return out;
}

void appendJsonString(std::ostream& os, const std::string& value) {
    os << '"' << jsonEscape(value) << '"';
}

void appendIntArray(std::ostream& os, const std::vector<int>& values) {
    os << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            os << ',';
        }
        os << values[i];
    }
    os << ']';
}

void appendBool(std::ostream& os, bool value) {
    os << (value ? "true" : "false");
}

void appendSteps(std::ostream& os, const std::vector<ManacherStep>& steps) {
    os << '[';
    for (std::size_t i = 0; i < steps.size(); ++i) {
        if (i > 0) {
            os << ',';
        }
        const ManacherStep& step = steps[i];
        os << '{';
        os << "\"pass\":";
        appendJsonString(os, step.pass);
        os << ",\"center\":" << step.center;
        os << ",\"mirror\":";
        if (step.mirror.has_value()) {
            os << *step.mirror;
        } else {
            os << "null";
        }
        os << ",\"reusedMirror\":";
        appendBool(os, step.reusedMirror);
        os << ",\"radiusBefore\":" << step.radiusBefore;
        os << ",\"radiusAfter\":" << step.radiusAfter;
        os << ",\"leftBefore\":" << step.leftBefore;
        os << ",\"rightBefore\":" << step.rightBefore;
        os << ",\"leftAfter\":" << step.leftAfter;
        os << ",\"rightAfter\":" << step.rightAfter;
        os << ",\"expansions\":" << step.expansions;
        os << ",\"rightBoundaryExtended\":";
        appendBool(os, step.rightBoundaryExtended);
        os << '}';
    }
    os << ']';
}

/**
 * Read all of stdin. Strip a single trailing "\n" or "\r\n" so typical
 * shell pipes (echo, here-strings) do not accidentally append a newline
 * to the analysed text. Embedded whitespace and newlines are preserved.
 */
std::string readInputFromStdin() {
    std::ostringstream buffer;
    buffer << std::cin.rdbuf();
    std::string input = buffer.str();

    if (!input.empty() && input.back() == '\n') {
        input.pop_back();
        if (!input.empty() && input.back() == '\r') {
            input.pop_back();
        }
    }

    return input;
}

std::string buildJson(const std::string& input,
                      const ManacherResult& result,
                      const std::vector<ManacherStep>* steps) {
    std::ostringstream os;

    os << '{';
    os << "\"input\":";
    appendJsonString(os, input);
    os << ",\"longestPalindrome\":";
    appendJsonString(os, result.longestPalindrome);
    os << ",\"startIndex\":" << result.startIndex;
    os << ",\"length\":" << result.length;
    os << ",\"oddRadii\":";
    appendIntArray(os, result.oddRadii);
    os << ",\"evenRadii\":";
    appendIntArray(os, result.evenRadii);
    os << ",\"complexity\":{";
    os << "\"time\":\"O(n)\",";
    os << "\"space\":\"O(n)\",";
    os << "\"n\":" << static_cast<int>(input.size());
    os << '}';

    if (steps != nullptr) {
        os << ",\"steps\":";
        appendSteps(os, *steps);
    }

    os << "}\n";
    return os.str();
}

void printUsage(const char* argv0) {
    std::cerr << "Usage: " << argv0 << " [--trace]\n"
              << "  Reads the input string from stdin.\n"
              << "  --trace  include per-centre Manacher execution steps\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    bool includeTrace = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--trace") {
            includeTrace = true;
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            printUsage(argv[0]);
            return 2;
        }
    }

    const std::string input = readInputFromStdin();

    if (includeTrace) {
        std::vector<ManacherStep> steps;
        const ManacherResult result = findLongestPalindromicSubstring(input, &steps);
        std::cout << buildJson(input, result, &steps);
    } else {
        const ManacherResult result = findLongestPalindromicSubstring(input);
        std::cout << buildJson(input, result, nullptr);
    }

    return 0;
}
