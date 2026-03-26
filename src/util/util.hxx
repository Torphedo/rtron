#pragma once
#include <algorithm>

namespace aux {
    template <typename T, typename U>
    void fill_with(T& collection, U value) {
        std::fill(collection.begin(), collection.end(), value);
    }
}