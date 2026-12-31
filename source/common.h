// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int64_t s64;

#define HIDDEN __attribute__((visibility("hidden")))
#define EXPORT __attribute__((visibility("default")))
#define NN(name) __asm__(name)
#define COUNT_OF(array) (sizeof(array) / sizeof((array)[0]))
