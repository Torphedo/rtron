#pragma once
#include <algorithm>

namespace aux {
    template <typename T, typename U>
    void fill_with(T& collection, U value) {
        std::fill(collection.begin(), collection.end(), value);
    }

    template <typename T, typename U, typename V>
    void sequentialFill(T& collection, U startVal, V maxVal) {
        const U range = maxVal - startVal;
        collection.resize(range);
        for (U i = 0; i < range; i++) {
            collection[i] = startVal + i;
        }
    }
}