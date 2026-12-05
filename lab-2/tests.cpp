#include "Array.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <utility>
#include <type_traits>

// Тест вставки элементов
TEST(ArrayTest, ConstructionAndGrowth) {
    Array<int> a;
    EXPECT_EQ(a.size(), 0);
    for (int i = 0; i < 100; ++i) EXPECT_EQ(a.insert(i), i);
    EXPECT_EQ(a.size(), 100);
    for (int i = 0; i < a.size(); ++i) EXPECT_EQ(a[i], i);
    Array<int> b(0);
    EXPECT_EQ(b.insert(42), 0);
    EXPECT_EQ(b[0], 42);
}

// Тест удаления элементов
TEST(ArrayTest, InsertAndRemove) {
    Array<int> a(2);
    a.insert(10);
    a.insert(30);
    EXPECT_EQ(a.insert(1, 20), 1);
    a.insert(0, 5);
    a.insert(a.size(), 40);
    ASSERT_EQ(a.size(), 5);
    EXPECT_EQ(a[0], 5);
    EXPECT_EQ(a[1], 10);
    EXPECT_EQ(a[2], 20);
    EXPECT_EQ(a[3], 30);
    EXPECT_EQ(a[4], 40);
    a.remove(2);
    a.remove(0);
    a.remove(a.size() - 1);
    ASSERT_EQ(a.size(), 2);
    EXPECT_EQ(a[0], 10);
    EXPECT_EQ(a[1], 30);
    a.remove(0);
    a.remove(0);
    EXPECT_EQ(a.size(), 0);
    a.insert(9);
    EXPECT_EQ(a[0], 9);
}

//Тест вставки элементов с одинаковыми значениями
TEST(ArrayTest, IndexAndAliasedInsertion) {
    Array<std::string> a(1);
    a.insert("hello");
    a.insert(0, a[0]);
    EXPECT_EQ(a[0], "hello");
    EXPECT_EQ(a[1], "hello");
    a[0] = "world";
    const auto& c = a;
    EXPECT_EQ(c[0], "world");
    EXPECT_EQ(c[1], "hello");
}

// Тест копирования и перемещения массивов
TEST(ArrayTest, CopyAndMove) {
    Array<std::string> a(1);
    a.insert("one");
    a.insert("two");
    Array<std::string> b(a);
    b[0] = "changed";
    EXPECT_EQ(a[0], "one");
    EXPECT_EQ(b[0], "changed");
    Array<std::string> c;
    c.insert("old");
    c = a;
    c[1] = "different";
    EXPECT_EQ(a[1], "two");
    c = c;
    EXPECT_EQ(c[1], "different");
    Array<std::string> d(std::move(a));
    EXPECT_EQ(a.size(), 0);
    ASSERT_EQ(d.size(), 2);
    EXPECT_EQ(d[0], "one");
    a.insert("reused");
    c = std::move(d);
    EXPECT_EQ(d.size(), 0);
    ASSERT_EQ(c.size(), 2);
    EXPECT_EQ(c[1], "two");
    c = std::move(c);
    EXPECT_EQ(c.size(), 2);
}

template<typename Iter>
std::vector<int> collect(Iter it, int size) {
    std::vector<int> result;
    if (size > 0) {
        for (;; it.next()) {
            result.push_back(it.get());
            if (!it.hasNext()) break;
        }
    }
    return result;
}

// Тест итераторов
TEST(IteratorTest, ForwardReverseAndConst) {
    Array<int> a;
    a.insert(1);
    a.insert(2);
    a.insert(3);
    auto it = a.iterator();
    EXPECT_EQ(it.get(), 1);
    EXPECT_TRUE(it.hasNext());
    it.set(10);
    EXPECT_EQ(a[0], 10);
    it.next();
    EXPECT_EQ(it.get(), 2);
    it.next();
    EXPECT_EQ(it.get(), 3);
    EXPECT_FALSE(it.hasNext());
    EXPECT_EQ(collect(a.iterator(), a.size()), (std::vector<int>{10, 2, 3}));
    EXPECT_EQ(collect(a.reverseIterator(), a.size()), (std::vector<int>{3, 2, 10}));
    auto r = a.reverseIterator();
    r.set(30);
    const auto& c = a;
    static_assert(std::is_same_v<decltype(c.iterator().get()), const int&>);
    EXPECT_EQ(collect(c.iterator(), c.size()), (std::vector<int>{10, 2, 30}));
    EXPECT_EQ(collect(c.reverseIterator(), c.size()), (std::vector<int>{30, 2, 10}));
}

//Тест итераторов на пустом массиве и массиве с одним элементом
TEST(IteratorTest, EmptyAndSingleElement) {
    Array<int> a;
    EXPECT_FALSE(a.iterator().hasNext());
    EXPECT_FALSE(a.reverseIterator().hasNext());
    EXPECT_TRUE(collect(a.iterator(), a.size()).empty());
    EXPECT_TRUE(collect(a.reverseIterator(), a.size()).empty());
    a.insert(7);
    EXPECT_FALSE(a.iterator().hasNext());
    EXPECT_FALSE(a.reverseIterator().hasNext());
    EXPECT_EQ(collect(a.iterator(), a.size()), (std::vector<int>{7}));
    EXPECT_EQ(collect(a.reverseIterator(), a.size()), (std::vector<int>{7}));
}

struct Tracked {
    inline static int alive = 0;
    inline static int moves = 0;
    int value;
    explicit Tracked(int v) : value(v) { ++alive; }
    Tracked(const Tracked& other) : value(other.value) { ++alive; }
    Tracked(Tracked&& other) noexcept : value(other.value) {
        ++alive; ++moves; other.value = -1;
    }
    Tracked& operator=(const Tracked&) = default;
    ~Tracked() { --alive; }
};

//Тест проверки количества живых объектов и перемещений при вставке и удалении элементов
TEST(ArrayTest, ObjectLifetimeAndMoves) {
    EXPECT_EQ(Tracked::alive, 0);
    {
        Tracked value(5);
        Array<Tracked> a(1);
        EXPECT_EQ(Tracked::alive, 1);
        a.insert(value);
        EXPECT_EQ(Tracked::alive, 2);
        Tracked::moves = 0;
        a.insert(value);
        EXPECT_GT(Tracked::moves, 0);
        Tracked::moves = 0;
        a.insert(0, value);
        EXPECT_GT(Tracked::moves, 0);
        EXPECT_EQ(Tracked::alive, 4);
        Tracked::moves = 0;
        a.remove(0);
        EXPECT_GT(Tracked::moves, 0);
        EXPECT_EQ(Tracked::alive, 3);
        EXPECT_EQ(a[0].value, 5);
        Array<Tracked> b(a);
        EXPECT_EQ(Tracked::alive, 5);
    }
    EXPECT_EQ(Tracked::alive, 0);
}

struct CopyOnly {
    int value;
    explicit CopyOnly(int v) : value(v) {}
    CopyOnly(const CopyOnly&) = default;
    CopyOnly(CopyOnly&&) = delete;
    CopyOnly& operator=(const CopyOnly&) = delete;
};

// Тест вставки элементов с типом, который можно только копировать
TEST(ArrayTest, CopyOnlyType) {
    Array<CopyOnly> a(1);
    a.insert(CopyOnly(1));
    a.insert(0, CopyOnly(2));
    ASSERT_EQ(a.size(), 2);
    EXPECT_EQ(a[0].value, 2);
    EXPECT_EQ(a[1].value, 1);
    a.remove(0);
    ASSERT_EQ(a.size(), 1);
    EXPECT_EQ(a[0].value, 1);
}
