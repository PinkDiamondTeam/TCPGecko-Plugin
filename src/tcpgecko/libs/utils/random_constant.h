#pragma once

#include <random>

constexpr int get_random_number() {
    static int i = 0;
    return i++;   
}