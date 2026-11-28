#include "math.h"

#define SCALE 1000

int abs(int x) {
    return x < 0 ? -x : x;
}

int min(int x, int y) {
    return x < y ? x : y;
}

int max(int x, int y) {
    return x > y ? x : y;
}

// Numero intero -> fixed point
int int_to_fixed(int value) {
    return value * SCALE;
}

// Fixed point -> intero (parte intera)
int fixed_to_int(int value) {
    return value / SCALE;
}

// Moltiplicazione fixed point
int fixed_mul(int a, int b) {
    return (int)(((long long)a * b) / SCALE);
}

// Divisione fixed point
int fixed_div(int a, int b) {
    if (b == 0) return 0;
    return (int)(((long long)a * SCALE) / b);
}