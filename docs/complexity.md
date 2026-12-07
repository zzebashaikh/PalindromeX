# Complexity Analysis

**PalindromeX · DSA III · Case Study 30**

---

## 1. Why naïve centre expansion can take O(n²)

A common approach expands around every odd and even centre until a mismatch:

- There are Θ(n) centres.
- A centre may expand Θ(n) steps in the worst case (for example, a long run of
  identical characters).

Without reuse of prior work, the total number of character comparisons can reach
Θ(n²). That is correct, but too slow for large `n` when a linear solution exists.

---

## 2. Why Manacher achieves O(n) time

Manacher still visits every centre once per pass (two passes: odd and even), but
it avoids repeating successful expansions that are already known from a larger
palindrome.

### Monotone right boundary

Each pass maintains a window `[l, r]` — the rightmost palindrome discovered so
far in that pass. When a centre extends past `r`, `r` is updated forward. Within
a single pass:

```text
r never decreases
```

Every successful expansion that discovers a new matched character pair increases
`r` (or has already been charged to a previous increase). Characters beyond the
current `r` are compared at most a constant number of times in that pass, so the
total expansion work is O(n) per pass and **O(n)** overall.

Mirror seeding (`min(radius[mirror], r − i + 1)`) copies known structure inside
`[l, r]` so centres inside the window do not restart from radius 0/1 blindly.

---

## 3. Auxiliary space: O(n)

The implementation stores:

| Structure | Size |
|-----------|------|
| `d1` (odd radii) | n integers |
| `d2` (even radii) | n integers |
| Result substring copy | O(length of LPS) ⊆ O(n) |

Optional execution tracing adds **O(n)** step records (`2n` events for `n > 0`).
Tracing is off by default so ordinary library calls do not allocate the step
vector.

No higher-order tables (e.g. n×n DP) are used.

---

## 4. Practical limitations

These are behavioural limits of the shipped implementation, not asymptotic
claims:

1. **Byte-oriented UTF-8.** Palindrome checks compare `char` / bytes. A UTF-8
   multi-byte code point is not treated as a single “character” for matching.
2. **Case sensitivity.** `'A'` and `'a'` differ; there is no locale folding.
3. **Index type.** Lengths and indices use `int` after casting from
   `size_t`. Extremely large strings beyond `INT_MAX` are outside the intended
   college-demo range (the HTTP bridge also caps input at 100 000 characters).
4. **UI display cap.** The web strip renders at most 500 cells for readability;
   the underlying C++ result still contains full `d1`/`d2` arrays.
5. **No asymptotic benchmarks in this repository.** Correctness is validated by
   unit tests and an exhaustive brute-force oracle for short strings. Wall-clock
   timings are not reported here.

---

## 5. Summary

| Resource | Bound | Intuition |
|----------|-------|-----------|
| Time | O(n) | Two linear passes; monotone `r`; mirror reuse |
| Extra space | O(n) | Radius arrays (+ optional O(n) trace) |
