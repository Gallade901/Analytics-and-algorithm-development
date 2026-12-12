#pragma once

#include <cstddef>
#include <utility>

namespace quicksort_detail {

inline constexpr std::ptrdiff_t insertionCutoff = 32;

//стивим пивот посередине который разделяет массив на две части > и < пивота
template<typename T, typename Compare>
T* partition(T* first, T* last, Compare& comp) {
    T* middle = first + (last - first) / 2;  // f m p    1 2 3 | 3 2 1 | 1 3 2 | 3 1 2 | 2 1 3| 2 3 1
    T* pivotSlot = last - 1;
    if (comp(*middle, *first)) std::swap(*middle, *first); // f m p        | 1 2 3 | 2 3 1 | 1 3 2 | 1 3 2 | 1 2 3| 2 3 1
    if (comp(*pivotSlot, *first)) std::swap(*pivotSlot, *first); // f m p  | 1 2 3 | 1 3 2 | 1 3 2 | 1 3 2 | 1 2 3| 1 3 2
    if (comp(*pivotSlot, *middle)) std::swap(*pivotSlot, *middle); // f m p| 1 2 3 | 1 2 3 | 1 2 3 | 1 2 3 | 1 2 3| 1 2 3
    if (middle != pivotSlot) std::swap(*middle, *pivotSlot);

    
    const T& pivot = *pivotSlot;
    T* left = first;
    T* right = pivotSlot;
    for (;;) {
        while (left != right && comp(*left, pivot)) ++left;
        while (left != right && comp(pivot, *(right - 1))) --right; // 70 60 ... 20 90 30 50
        if (left == right) break;

        --right;
        if (left == right) break;
        std::swap(*left, *right);
        ++left;
    }

    if (left != pivotSlot) std::swap(*left, *pivotSlot);
    return left;
}

template<typename T, typename Compare>
void insertionSort(T* first, T* last, Compare& comp) {
    for (T* current = first + 1; current != last; ++current) {
        T* position = current;
        while (position != first && comp(*current, *(position - 1))) {
            --position;// с конца ищем вставку
        }
        if (position != current) {// уже на месте
            T value(std::move(*current));// сдвигаем элементы и вставляем новый в нжуное место
            for (T* hole = current; hole != position; --hole) {
                *hole = std::move(*(hole - 1));
            }
            *position = std::move(value);
        }
    }
}

template<std::ptrdiff_t Cutoff, typename T, typename Compare>
void quickSort(T* first, T* last, Compare& comp) {
    if (first == last) return;

    while (last - first > 1) {
        if (last - first <= Cutoff) {
            insertionSort(first, last, comp);
            return;
        }

        T* pivot = quicksort_detail::partition(first, last, comp);
        T* right = pivot + 1;
        if (pivot - first < last - right) { // ограничиваем глубину рекурсии O log(N)
            quickSort<Cutoff>(first, pivot, comp);
            first = right;
        } else {
            quickSort<Cutoff>(right, last, comp);
            last = pivot;
        } 
    }
}

} // namespace quicksort_detail

template<typename T, typename Compare>
void sort(T* first, T* last, Compare comp) {
    quicksort_detail::quickSort<quicksort_detail::insertionCutoff>(first, last, comp);
}
