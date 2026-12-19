// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Fixed point arithemtics, implementation.
 */

#pragma once

#include <stdlib.h>
#include "doomtype.hpp"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

/*
 * Fixed point, 32bit as 16.16.
 */

#define FRACBITS 16
#define FRACUNIT (1<<FRACBITS)

typedef int fixed_t;
typedef unsigned int ufixed_t;

/*
 * Absolute Value
 *
 * killough 5/10/98: In djgpp, use inlined assembly for performance
 * killough 9/05/98: better code seems to be gotten from using inlined C
 */

// e6y
// Microsoft and Intel compilers produce stupid and slow code for asm version of D_abs:
//
// mov    DWORD PTR $T49478[esp+12], eax
// mov    eax, DWORD PTR $T49478[esp+12]
//
// Plane abs() generates absolutely the same code as in asm version of D_abs(),
// so we do not need additional implementations for abs() at all.
//
// btw, GCC generates code without nonsenses

#define D_abs abs

// Vanilla's fixed-point arithmetic wraps around on overflow, and demos depend on the result.
// Signed overflow is undefined behaviour (the optimiser assumes it cannot happen), so these compute in uint32_t.

[[nodiscard]]
inline constexpr fixed_t WrappingAdd(const fixed_t left, const fixed_t right)
{
	return static_cast<fixed_t>(static_cast<uint32_t>(left) + static_cast<uint32_t>(right));
}

[[nodiscard]]
inline constexpr fixed_t WrappingSub(const fixed_t left, const fixed_t right)
{
	return static_cast<fixed_t>(static_cast<uint32_t>(left) - static_cast<uint32_t>(right));
}

// The plain integer product of two numbers; to multiply two fixed-point numbers use `FixedMul`.
[[nodiscard]]
inline constexpr fixed_t WrappingMul(const fixed_t left, const fixed_t right)
{
	return static_cast<fixed_t>(static_cast<uint32_t>(left) * static_cast<uint32_t>(right));
}

// The absolute value, except that INT32_MIN (which has no positive counterpart) stays INT32_MIN.
[[nodiscard]]
inline constexpr fixed_t WrappingAbs(const fixed_t value)
{
	return value < 0 ? WrappingSub(0, value) : value;
}

/*
 * Fixed Point Multiplication
 */

/* CPhipps - made __inline__ to inline, as specified in the gcc docs
 * Also made const */

// const: the result depends only on the arguments; nothing else is read or changed.
[[nodiscard]]
inline constexpr fixed_t FixedMul(fixed_t a, fixed_t b)
{
	return (fixed_t)((int64_t)a * b >> FRACBITS);
}

// const: the result depends only on the arguments; nothing else is read or changed.
[[nodiscard]]
inline constexpr int64_t FixedMul64(int64_t a, int64_t b)
{
	return a * b >> FRACBITS;
}

/*
 * Fixed Point Division
 */

// const: the result depends only on the arguments; nothing else is read or changed.
[[nodiscard]]
inline constexpr fixed_t FixedDiv(const fixed_t a, const fixed_t b)
{
	// Saturate when the quotient would not fit.
	// Either operand can be INT32_MIN, because that is what this function returns when it saturates below zero;
	// INT32_MIN / 0 needs the test for zero, every other division by zero is caught by the comparison.
	if(b == 0 || (WrappingAbs(a) >> 14) >= WrappingAbs(b))
		return ((a ^ b) >> 31) ^ INT32_MAX; // INT32_MIN when the signs differ, else INT32_MAX, without a branch

	return static_cast<fixed_t>((static_cast<int64_t>(a) << FRACBITS) / b);
}

/* CPhipps -
 * FixedMod - returns a % b, guaranteeing 0<=a<b
 * (notice that the C standard for % does not guarantee this)
 */

// const: the result depends only on the arguments; nothing else is read or changed.
[[nodiscard]]
inline constexpr fixed_t FixedMod(fixed_t a, fixed_t b)
{
	if(b & (b - 1))
	{
		fixed_t r = a % b;
		return ((r < 0) ? r + b : r);
	}
	else
		return (a & (b - 1));
}

// const: the result depends only on the arguments; nothing else is read or changed.
[[nodiscard]]
inline constexpr fixed_t Scale(fixed_t a, fixed_t b, fixed_t c)
{
	return (fixed_t)(((int64_t)a * b) / c);
}

#ifdef __cplusplus
}
#endif
