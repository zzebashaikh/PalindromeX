# PalindromeX — Longest Palindromic Substring Analyzer

**DSA III · Case Study No. 30**  
**C++17 · Manacher’s Algorithm · Local HTML visualiser**

PalindromeX finds the **leftmost longest palindromic substring** of an input
string in **O(n)** time and **O(n)** auxiliary space using Manacher’s algorithm
with separate odd (`d1`) and even (`d2`) radius arrays.

---

## 1. Project overview

| Layer | Role |
|-------|------|
| **C++17** | Authoritative algorithm engine (`manacher`, CLI, JSON driver, tests) |
| **Python 3 (stdlib)** | Local HTTP bridge only — spawns C++, returns JSON |
| **HTML / CSS / JS** | Visualisation and walkthrough UI — **does not** reimplement Manacher |

The browser never computes LPS, `d1`, or `d2`. When the walkthrough is enabled,
step events come from instrumentation inside the **same** C++ loops.

---

## 2. Problem statement

Given a string `s` of length `n`, return a contiguous substring that is a
palindrome and has maximum length. If several substrings share that length,
return the **leftmost** one (smallest start index).

---

## 3. Objectives

1. Implement Manacher’s algorithm correctly in C++17.
2. Expose odd and even radius arrays for study and visualisation.
3. Validate with boundary cases, ties, large inputs, and a brute-force oracle.
4. Provide a local demo UI that visualises **C++** results and optional traces.
5. Document algorithm choice, complexity, architecture, and limitations.

---

## 4. Why Manacher’s algorithm

| Approach | Typical time | Notes |
|----------|--------------|-------|
| Expand around every centre | O(n²) worst case | Simple, but repeats work |
| DP table `P[i][j]` | O(n²) time and space | Heavy for large `n` |
| **Manacher (d1/d2)** | **O(n)** time, **O(n)** space | Reuses mirrored radii inside `[l,r]` |

Manacher was selected because it meets the linear-time requirement while
remaining modular enough for a college DSA case study and for emitting an
educational execution trace without a second algorithm.

---

## 5. Odd and even radius arrays

| Array | Meaning | Length at centre |
|-------|---------|------------------|
| `d1[i]` (odd) | Radius of odd palindrome centred at index `i` | `2 × d1[i] − 1` |
| `d2[i]` (even) | Radius of even palindrome centred in the gap before `i` | `2 × d2[i]` |

See [docs/algorithm.md](docs/algorithm.md) for formal definitions.

---

## 6–8. Algorithm, mirror reuse, complexity

**Idea.** Maintain the rightmost known palindrome window `[l, r]`. For a centre
inside that window, seed the radius from its mirror (capped by the distance to
`r`), then expand only if needed. The right edge `r` advances monotonically per
pass, so total expansion work is linear.

**Complexity.** Time **O(n)**; auxiliary space **O(n)** for `d1` and `d2`
(plus O(n) if tracing is enabled). Details: [docs/complexity.md](docs/complexity.md).

**Comparison rules.** Case-sensitive; byte-oriented (`std::string`); leftmost
tie-break.

### Worked example: `"abba"`

| i | char | d1 | d2 |
|--:|:----:|---:|---:|
| 0 | a | 1 | 0 |
| 1 | b | 1 | 0 |
| 2 | b | 1 | **2** → `"abba"` |
| 3 | a | 1 | 0 |

Longest palindrome: `"abba"` at start `0`, length `4`.

---

## 9. Project architecture

```text
Browser (HTML/CSS/JS)
        │  POST /analyze  { "text": "...", "trace": true|false }
        ▼
Python bridge (bridge/server.py)     ← no algorithm logic
        │  subprocess: build/analyze_json [--trace]
        ▼
C++ analyze_json → findLongestPalindromicSubstring()
        │
        ▼
JSON  (LPS, indices, d1, d2, optional steps)
```

---

## 10. Folder structure

```text
PalindromeX/
├── cpp/
│   ├── manacher.h / manacher.cpp   # Core algorithm + optional trace
│   ├── main.cpp                    # Human-readable CLI
│   └── analyze_json.cpp            # JSON driver (± --trace)
├── tests/test_manacher.cpp         # Unit, edge, oracle, trace tests
├── bridge/server.py                # Local HTTP bridge (stdlib)
├── web/                            # Frontend (index.html, styles.css, app.js)
├── docs/
│   ├── algorithm.md
│   └── complexity.md
├── CMakeLists.txt
├── README.md
└── .gitignore
```

---

## 11. Technologies used

- C++17, CMake ≥ 3.14  
- Python 3 standard library (`http.server`, `json`, `subprocess`)  
- HTML5, CSS3, vanilla JavaScript  

No npm, React, databases, or third-party JSON libraries.

---

## 12. Build and execution

**Requirements:** C++17 compiler, CMake 3.14+, Python 3.

```bash
cd PalindromeX
cmake -S . -B build
cmake --build build
```

| Binary | Purpose |
|--------|---------|
| `build/palindromex` | Interactive / argv CLI |
| `build/analyze_json` | JSON on stdin (`--trace` optional) |
| `build/test_manacher` | Automated test suite |

```bash
./build/palindromex racecar
printf 'abba' | ./build/analyze_json
printf 'abba' | ./build/analyze_json --trace
./build/test_manacher
cd build && ctest --output-on-failure
```

---

## 13. Launch the visualiser

```bash
cmake --build build          # ensure analyze_json exists
python3 bridge/server.py
```

Open **http://127.0.0.1:8765/**

---

## 14. Using the walkthrough

1. Enter a string (or click an example).  
2. Enable **Algorithm walkthrough**.  
3. Click **Analyze** (requests `trace: true` → C++ `--trace`).  
4. Use **Previous / Next / Play / Pause / Reset**.  
5. Inspect centre, mirror, radii, `[l,r]`, and the explanation panel — all from
   the selected C++ `steps[]` event.

Without the checkbox, analysis stays compact (no `steps` key).

---

## 15. Sample input / output

**CLI**

```text
Input: racecar
Longest palindrome: racecar
Start index: 0
Length: 7
d1: [1, 1, 1, 4, 1, 1, 1]
d2: [0, 0, 0, 0, 0, 0, 0]
```

**JSON (compact)**

```json
{
  "input": "abba",
  "longestPalindrome": "abba",
  "startIndex": 0,
  "length": 4,
  "oddRadii": [1, 1, 1, 1],
  "evenRadii": [0, 0, 2, 0],
  "complexity": { "time": "O(n)", "space": "O(n)", "n": 4 }
}
```

---

## 16. Testing and validation results

| Suite | Result |
|-------|--------|
| CTest / `test_manacher` | **36 / 36** passing |
| Brute-force oracle | All strings length 0–10 over `{a,b,c}` (**88 573** cases) |
| Large input | ~100 000-character synthetic case |
| JSON driver | Escaping, empty input, quotes/backslashes validated |
| Bridge | Trace on/off vs direct `analyze_json` (**19 / 19** checks in Phase 3.5) |
| Frontend | LPS / radii / walkthrough fields match C++ JSON in browser checks |

---

## 17. Known limitations

- Byte-oriented UTF-8 (not grapheme / code-point aware).  
- Case-sensitive comparisons.  
- Bridge max text length: 100 000 characters.  
- UI character strip displays at most 500 cells.  
- Local demo only (bridge must run on the same machine).  
- No wall-clock performance benchmark suite in this repository.  
- Presentation slides (PowerPoint) are out of scope for this codebase.

---

## Documentation map

| Document | Contents |
|----------|----------|
| [docs/algorithm.md](docs/algorithm.md) | Modelling, d1/d2, mirrors, extraction, ties |
| [docs/complexity.md](docs/complexity.md) | O(n²) vs O(n), monotone `r`, space, limits |

---

## License / academic use

Prepared as a university DSA III case-study submission. Reuse according to your
course policy.
