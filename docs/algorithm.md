# Manacher’s Algorithm — Technical Notes

**PalindromeX · DSA III · Case Study 30**

This document describes how the C++17 implementation finds the longest
palindromic substring. The visualiser and Python bridge do not recompute these
results; they only display JSON produced by the native engine.

---

## 1. Problem modelling

**Input.** A string `s` of length `n` (possibly empty), treated as a sequence of
bytes (`std::string`).

**Output.** The leftmost longest contiguous substring of `s` that is a
palindrome, together with its start index, length, and the full odd/even radius
arrays used by the algorithm.

---

## 2. Palindrome definition

A substring `s[L..R]` is a palindrome if and only if

```text
s[L + k] == s[R - k]   for all k = 0 .. ⌊(R − L)/2⌋
```

Comparisons are **case-sensitive** and **byte-oriented** (`'a' ≠ 'A'`). Multi-byte
UTF-8 characters are not decoded into Unicode code points.

Every single character is a palindrome of length 1. The empty string has no
characters; the implementation returns length 0.

---

## 3. Odd and even centres

Every non-empty palindrome has a centre:

| Kind | Centre | Example |
|------|--------|---------|
| Odd length | A character index `i` | `"aba"` centred at `'b'` |
| Even length | The gap between `i−1` and `i` | `"abba"` centred between the two `'b'`s |

Manacher processes **all** odd centres and **all** even centres separately.

---

## 4. Radius arrays `d1` and `d2`

### Odd radii (`d1`)

`d1[i]` is the largest integer such that the odd palindrome centred at `i` has
length `2 · d1[i] − 1`. Equivalently, `s[i − d1[i] + 1 .. i + d1[i] − 1]` is a
palindrome and cannot be extended further.

### Even radii (`d2`)

`d2[i]` is the largest integer such that the even palindrome centred in the gap
before index `i` has length `2 · d2[i]`. The covered range is
`s[i − d2[i] .. i + d2[i] − 1]`. When `d2[i] = 0`, there is no even palindrome
at that gap (always true for `i = 0`).

---

## 5. Mirror reuse

Naïve expansion around every centre can re-compare the same pairs of characters
many times. Manacher keeps a rightmost known palindrome window `[l, r]`.

For a new centre `i` with `i ≤ r`:

- **Odd pass:** mirror `j = l + r − i`
- **Even pass:** mirror `j = l + r − i + 1`

The algorithm seeds the radius with

```text
min(radius[j], r − i + 1)
```

and only expands further when that bound is not tight. If `i > r`, there is no
applicable mirror (`mirror = null` in the optional execution trace) and the
radius starts fresh (`1` for odd, `0` for even).

---

## 6. Boundary updates

After computing the radius at centre `i`, the covered right edge is compared
with `r`:

- **Odd:** covered right = `i + d1[i] − 1`; if greater than `r`, set  
  `l = i − (d1[i] − 1)`, `r = covered right`.
- **Even:** if `d2[i] > 0` and `i + d2[i] − 1 > r`, set  
  `l = i − d2[i]`, `r = i + d2[i] − 1`.

Each pass maintains its own `[l, r]`. Across a pass, `r` never decreases, which
is the key to linear total expansion work.

---

## 7. Longest-palindrome extraction

After both passes fill `d1` and `d2`, the implementation scans every centre:

- Odd candidate length = `2 · d1[i] − 1`, start = `i − d1[i] + 1`
- Even candidate length = `2 · d2[i]` (ignored when 0), start = `i − d2[i]`

It keeps the maximum length. Ties break by **smallest start index** (leftmost).

---

## 8. Optional execution trace

When requested, the **same** loops append a `ManacherStep` after each centre.
Trace fields (`radiusBefore`, `radiusAfter`, `mirror`, `[l,r]` before/after,
expansions, etc.) record the live algorithm state. They are not reconstructed
afterwards by a second implementation.

---

## References (conceptual)

Classic two-array Manacher formulation as used in competitive-programming
references (e.g. CP-Algorithms “Manacher’s Algorithm”).
