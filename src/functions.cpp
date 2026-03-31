// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: http://www.viva64.com

#include <iostream>
#include <cmath>
#include <vector>
#include <numbers>

#include "functions.hpp"

double function1(double x, double y) {
    double sum = 0.0;

    for (int i = -2; i <= 2; ++i) {
        const double y_part = std::pow(y - 16.0 * i, 6);
        const double i_offset = 5.0 * (i + 2);
        
        for (int j = -2; j <= 2; ++j) {
            const double term = i_offset + j + 3 + std::pow(x - 16.0 * j, 6) + y_part;
            sum += 1.0 / term;
        }
    }
    return 1.0 / (0.002 + sum);
}

double function2(double x, double y) {
    const double a = 20.0;
    const double b = 0.2;
    const double c = 2.0 * std::numbers::pi;

    const double term1 = -a * std::exp(-b * std::sqrt(0.5 * (x * x + y * y)));
    const double term2 = -std::exp(0.5 * (std::cos(c * x) + std::cos(c * y)));

    return term1 + term2 + a + std::numbers::e;
}

double function3(double x, double y) {
    const int m = 5;
    const double a1[] = {1, 2, 1, 1, 5};
    const double a2[] = {4, 5, 1, 2, 4};
    const double c[]  = {2, 1, 4, 7, 2};

    const double neg_pi_inv = -1.0 / std::numbers::pi;

    double sum = 0.0;
    for (int i = 0; i < m; ++i) {
        const double x_part = x - a1[i];
        const double y_part = y - a2[i];
        const double term = x_part * x_part + y_part * y_part;

        const double pi_term = std::numbers::pi * term;
        sum += c[i] * std::exp(neg_pi_inv * term) * std::cos(pi_term);
    }

    return -sum;
}
