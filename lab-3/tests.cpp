#include "QuickSort.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

bool ascending(const int& a, const int& b) { return a < b; }

void expectMatchesStdSort(std::vector<int> values) {
    auto expected = values;
    std::sort(expected.begin(), expected.end());
    ::sort(values.data(), values.data() + values.size(), ascending);
    EXPECT_EQ(values, expected);
}

TEST(QuickSort, EmptyAndSingleElementRanges) { //пустые и с одним элементом диапазоны
    int data[] = {7, 9};
    int comparisons = 0;
    auto comp = [&comparisons](const int& a, const int& b) {
        ++comparisons;
        return a < b;
    };

    ::sort<int>(nullptr, nullptr, comp);
    ::sort(data + 1, data + 1, comp);
    ::sort(data, data + 1, comp);

    EXPECT_EQ(comparisons, 0);
    EXPECT_EQ(data[0], 7);
    EXPECT_EQ(data[1], 9);
}

TEST(QuickSort, TwoElements) { // два элемента
    expectMatchesStdSort({1, 2});
    expectMatchesStdSort({2, 1});
    expectMatchesStdSort({1, 1});
}

TEST(QuickSort, SortsOnlyTheRequestedSubrange) { // сортируем только запрошенный поддиапазон
    std::vector<int> values(100);
    std::iota(values.rbegin(), values.rend(), -50); // 49 ... -50
    auto expected = values;
    std::sort(expected.begin() + 3, expected.end() - 2);

    ::sort(values.data() + 3, values.data() + values.size() - 2, ascending);

    EXPECT_EQ(values, expected);
}

TEST(QuickSort, SortedReverseAndAllEqualInputs) { // отсортированный, обратный и одинаковые данные 
    std::vector<int> values(4096);
    std::iota(values.begin(), values.end(), -2048); // -2048 ... 2047
    expectMatchesStdSort(values);

    const auto expected = values;
    std::reverse(values.begin(), values.end());
    std::size_t comparisons = 0;
    ::sort(values.data(), values.data() + values.size(), [&](const int& a, const int& b) {
        ++comparisons;
        return a < b;
    });
    EXPECT_EQ(values, expected);
    EXPECT_LT(comparisons, values.size() * 12); // сравнение < N log(N) 

    std::fill(values.begin(), values.end(), 8); // одинаковые 
    expectMatchesStdSort(values);
}

TEST(QuickSort, DuplicatesAndExtremeIntegerValues) { // дубликаты и экстремальные значения int
    const int keys[] = {std::numeric_limits<int>::max(), 0, -4,
                        std::numeric_limits<int>::min(), 3};
    std::vector<int> values(1024);
    for (std::size_t i = 0; i < values.size(); ++i) values[i] = keys[i % std::size(keys)];
    expectMatchesStdSort(values);
}

TEST(QuickSort, RandomInputsAcrossInsertionCutoff) { // рандомные данные 
    std::mt19937 engine(9823);
    std::uniform_int_distribution<int> value(-1000, 1000);
    const auto cutoff = quicksort_detail::insertionCutoff;
    for (std::ptrdiff_t size : {cutoff - 1, cutoff, cutoff + 1, cutoff * 2,// перебираем размеры массива относительно cutoff
                               std::ptrdiff_t{100}, std::ptrdiff_t{4096}}) {
        SCOPED_TRACE(size);
        std::vector<int> values(size);
        for (int repeat = 0; repeat < 10; ++repeat) { // случайные данные 10 раз
            std::generate(values.begin(), values.end(), [&] { return value(engine); });
            expectMatchesStdSort(values);
        }
    }
}

TEST(QuickSort, OrganPipeInput) { // входные данные в виде горы 1234...4321
    std::vector<int> values(16384);
    auto mid = values.begin() + values.size() / 2;
    std::iota(values.begin(), mid, 0);
    std::iota(values.rbegin(), std::make_reverse_iterator(mid), 0);
    expectMatchesStdSort(values);
}

TEST(QuickSort, DescendingOrderForFloatingPointValues) { // вещественные числа в порядке убывания
    std::vector<double> values;
    for (int i = 0; i < 128; ++i) values.push_back(((i * 13) % 31 - 15) / 4.0);
    const std::greater<double> comp;
    auto expected = values;
    std::sort(expected.begin(), expected.end(), comp);

    ::sort(values.data(), values.data() + values.size(), comp);

    EXPECT_EQ(values, expected);
}

TEST(QuickSort, SortsStrings) { // строки
    const std::string words[] = {"z", "long string that exceeds the small-string buffer",
                                 "", "abc", "ab", "a", "ABC"};
    std::vector<std::string> values;
    for (int i = 0; i < 160; ++i) values.push_back(words[i % std::size(words)]);
    auto expected = values;
    std::sort(expected.begin(), expected.end());

    ::sort(values.data(), values.data() + values.size(), std::less<std::string>{});

    EXPECT_EQ(values, expected);
}

struct Record {
    int key;
    std::string label;
};

struct RecordKeys {
    bool descending;

    bool operator()(const Record& a, const Record& b) const {
        return descending ? a.key > b.key : a.key < b.key;
    }
};

TEST(QuickSort, PreservesDistinctRecordsWithEquivalentKeys) { // записи с одинаковыми ключами
    std::vector<Record> values;
    for (int i = 0; i < 120; ++i) values.push_back({i % 7, std::to_string(i)});
    const auto original = values;
    const RecordKeys comp{true};

    ::sort(values.data(), values.data() + values.size(), comp); // сортировка по убыванию ключа

    EXPECT_TRUE(std::is_sorted(values.begin(), values.end(), comp)); // 
    EXPECT_TRUE(std::is_permutation(values.begin(), values.end(), original.begin(), // проверка сохранности элементов
                                   [](const Record& a, const Record& b) {
                                       return a.key == b.key && a.label == b.label;
                                   }));
}

TEST(QuickSort, SupportsMoveOnlyElementsInBothAlgorithms) { // поддержка move элементов 
    constexpr int cutoff = static_cast<int>(quicksort_detail::insertionCutoff);
    for (const int size : {cutoff, 4 * cutoff}) {
        SCOPED_TRACE(size);
        std::vector<std::unique_ptr<int>> values;
        for (int i = size - 1; i >= 0; --i) values.push_back(std::make_unique<int>(i));

        ::sort(values.data(), values.data() + values.size(), [](const auto& a, const auto& b) {
            return *a < *b;
        });

        for (int i = 0; i < size; ++i) {
            ASSERT_NE(values[i], nullptr);
            EXPECT_EQ(*values[i], i);
        }
    }
}

} // namespace
