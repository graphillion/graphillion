/*
 * TdZdd: a Top-down/Breadth-first Decision Diagram Manipulation Framework
 * by Hiroaki Iwashita <iwashita@erato.ist.hokudai.ac.jp>
 * Copyright (c) 2014 ERATO MINATO Project
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#pragma once

#include <climits>

namespace tdzdd {

/// Saturation rule shared by every step-1 linear range subclass: when the
/// declared upper bound never bites, contains(d) is true on the whole
/// reachable interval, so the counter may collapse to `min`. Otherwise
/// returning `reachableMax` signals "no saturation".
inline int linearRangeSaturationPoint(int min, int max, int step,
                                      int reachableMax) {
    return (step == 1 && max >= reachableMax) ? min : reachableMax;
}

// The upper bound of {min, min + step, ..., <= max} cannot bite on degrees
// up to reachableMax.
inline bool linearRangeFolds(int min, int max, int step, int reachableMax) {
    if (max >= reachableMax) return true;  // also keeps INT_MAX from overflowing
    int last = min + (max - min) / step * step;
    return last + step > reachableMax;
}

// The step - 1 degrees below min are outside the range, like the off-step
// degrees above it, so the cycle can start there and use fewer counter values.
inline int linearRangeFoldPoint(int min, int max, int step,
                                int reachableMax) {
    if (!linearRangeFolds(min, max, step, reachableMax)) return reachableMax;
    return min - step + 1 > 0 ? min - step + 1 : 0;
}

inline int linearRangeFoldPeriod(int min, int max, int step,
                                 int reachableMax) {
    return linearRangeFolds(min, max, step, reachableMax) ? step : 1;
}

struct IntSubset {
    virtual ~IntSubset() {
    }

    virtual bool contains(int x) const = 0;

    virtual int lowerBound() const {
        return 0;
    }

    virtual int upperBound() const {
        return INT_MAX;
    }

    /// Saturation point: smallest k such that contains(d) is constant for
    /// every reachable d in [k, reachableMax]. DegreeConstraint clamps its
    /// per-vertex degree counter to this value so equivalent counter
    /// states get merged. The default returns reachableMax (no saturation
    /// possible), which the caller can treat as a no-op cap because the
    /// counter cannot grow past reachableMax anyway.
    virtual int saturationPoint(int reachableMax) const {
        return reachableMax;
    }

    /// Fold point k and period p: for reachable d >= k,
    /// contains(d) == contains(k + (d - k) % p). DegreeConstraint uses them
    /// in place of saturationPoint() only when it is built with fold = true.
    virtual int foldPoint(int reachableMax) const {
        return saturationPoint(reachableMax);
    }

    virtual int foldPeriod(int /*reachableMax*/) const {
        return 1;
    }
};

class IntRange: public IntSubset {
    int const min;
    int const max;
    int const step;

public:
    IntRange(int min = 0, int max = INT_MAX, int step = 1)
            : min(min), max(max), step(step) {
    }

    bool contains(int x) const {
        if (x < min || max < x) return false;
        return (x - min) % step == 0;
    }

    int lowerBound() const {
        return min;
    }

    int upperBound() const {
        return max;
    }

    int saturationPoint(int reachableMax) const {
        return linearRangeSaturationPoint(min, max, step, reachableMax);
    }

    int foldPoint(int reachableMax) const {
        return linearRangeFoldPoint(min, max, step, reachableMax);
    }

    int foldPeriod(int reachableMax) const {
        return linearRangeFoldPeriod(min, max, step, reachableMax);
    }
};

} // namespace tdzdd
