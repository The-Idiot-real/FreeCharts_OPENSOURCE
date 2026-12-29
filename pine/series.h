#pragma once
#include <vector>
#include <cmath>

template<typename T>
struct Series {
    std::vector<T> data;

    T get(int index, int offset = 0) const {
        int i = index - offset;
        if (i < 0) return std::numeric_limits<T>::quiet_NaN();
        return data[i];
    }

    void push(T v) {
        data.push_back(v);
    }
};
