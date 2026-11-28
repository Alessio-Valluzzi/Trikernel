#ifndef MATH_H
#define MATH_H

#include "types.h"

#define SCALE 1000

int abs(int x);
int min(int x, int y);
int max(int x, int y);

int int_to_fixed(int value);
int fixed_to_int(int value);

int fixed_mul(int a, int b);
int fixed_div(int a, int b);

#endif