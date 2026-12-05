#pragma once // Защита от повторного инклюда 

#include <cassert>
#include <cstdlib>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

template<typename T> // шаблон класса для любого типа T
class Array final {
private:
    void* memory_ = nullptr;  // адресс на malloc. (может быть не кратен sizeof(T) из-за выравнивания) // в free нужно передать только его
    T* data_ = nullptr; // выровненный адресс на реальные T 
    int size_ = 0; // количество T
    int capacity_ = 0; // количество T, под которые выделена память

    // Выделение памяти под capacity элементов T
    static T* allocate(int capacity, void*& memory) { 
        if (capacity == 0) {
            memory = nullptr;
            return nullptr;
        }
        constexpr std::size_t extra = alignof(T) - 1; // выравнивание памяти под T (constexpr - вычисляется на этапе компиляции) 
        if (static_cast<std::size_t>(capacity) > //extr - максимально плохой случай для выравнивания
            (std::numeric_limits<std::size_t>::max() - extra) / sizeof(T))
            throw std::bad_alloc(); // проверка на переполнение size_t
        const std::size_t bytes = static_cast<std::size_t>(capacity) * sizeof(T);
        std::size_t space = bytes + extra;
        memory = std::malloc(space);
        if (!memory) throw std::bad_alloc();
        void* aligned = memory;
        return static_cast<T*>(std::align(alignof(T), bytes, aligned, space)); // сдвиг
    }

    static void destroy(T* data, int first, int last) noexcept { // noexcept - не бросаем исключения контракт
        while (last > first) data[--last].~T();
    }

    // Перемещает source в destination
    static void relocate(T* destination, T& source) {
        if constexpr (std::is_move_constructible_v<T>) // проверка на конструктор перемещения
            ::new (static_cast<void*>(destination)) T(std::move(source)); // перемещаем объект в новое место путем вызова конструктора перемещения
        else
            ::new (static_cast<void*>(destination)) T(source); // копируем объект, source почистится в деструкторе
    }

    void release() noexcept { // деструктор
        destroy(data_, 0, size_);
        std::free(memory_);
        memory_ = nullptr;
        data_ = nullptr;
        size_ = capacity_ = 0;
    }
    // Обмен массивов между собой (для реализации move конструктора и оператора присваивания)
    void swap(Array& other) noexcept {
        std::swap(memory_, other.memory_);
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }
    // увеличение массива
    void grow() {
        const int max = std::numeric_limits<int>::max();
        if (capacity_ == max) throw std::length_error("Array is too large");
        const int newCapacity = capacity_ == 0 ? 1 :
            (capacity_ > max / 2 ? max : capacity_ * 2); // удваеваем или = 1
        void* newMemory = nullptr;
        T* newData = allocate(newCapacity, newMemory); //выделение нового блока
        int constructed = 0;
        try {
            for (; constructed < size_; ++constructed)
                relocate(newData + constructed, data_[constructed]); // перемещение в newData элементов
        } catch (...) {
            destroy(newData, 0, constructed);
            std::free(newMemory);
            throw;
        }
        destroy(data_, 0, size_); // очищаем старый и переприсваевам параметры
        std::free(memory_);
        memory_ = newMemory;
        data_ = newData;
        capacity_ = newCapacity;
    }

    // На чтение и запись или только на чтение
    template<bool IsConst>
    class BasicIterator {
    protected:
        using Owner = std::conditional_t<IsConst, const Array, Array>; // const Array если true, иначе просто = Array
        Owner* owner_; // Array
        int index_; // индекс текущего элемента
        int step_; // шаг итератора (1 или -1)

        BasicIterator(Owner& owner, bool reverse) 
            : owner_(&owner), index_(reverse ? owner.size_ - 1 : 0), // инициализация
              step_(reverse ? -1 : 1) {}
        friend class Array<T>; // дляя созздания итератора

        bool valid() const {
            return index_ >= 0 && index_ < owner_->size_; // индекс в пределах массива
        }

    public:
        const T& get() const {
            assert(valid());
            return (*owner_)[index_];
        }

        void next() {
            assert(hasNext());
            index_ += step_;
        }

        bool hasNext() const { 
            return valid() && (step_ > 0 ? index_ < owner_->size_ - 1 : index_ > 0);
        }
    };

public:
    class Iterator : public BasicIterator<false> {
    private:
        Iterator(Array& owner, bool reverse)
            : BasicIterator<false>(owner, reverse) {}
        friend class Array<T>;

    public:
        void set(const T& value) {
            assert(this->valid());
            (*this->owner_)[this->index_] = value;
        }
    };

    using ConstIterator = BasicIterator<true>;

    Array() : Array(8) {}

    explicit Array(int capacity) : capacity_(capacity) { 
        if (capacity < 0) throw std::invalid_argument("Negative capacity");
        data_ = allocate(capacity_, memory_);
    }

    ~Array() { release(); } // деструктор

    Array(const Array& other) : Array(other.capacity_) { // copy конструктор, выделяет память под capacity_ 
        for (; size_ < other.size_; ++size_)
            ::new (static_cast<void*>(data_ + size_)) T(other.data_[size_]); // копируем каждый элемент
    }

    Array(Array&& other) noexcept { swap(other); } // move конструктор, меняем пустоту на значение

    Array& operator=(const Array& other) { // copy присваивание, сначала копируем потом swap
        if (this != &other) {
            Array copy(other);
            swap(copy);
        }
        return *this;
    }

    Array& operator=(Array&& other) noexcept { // move присваивание, сначала очистка потом swap
        if (this != &other) {
            release();
            swap(other);
        }
        return *this;
    }

    int insert(const T& value) { return insert(size_, value); } //в конец

    int insert(int index, const T& value) {
        assert(index >= 0 && index <= size_);
        T saved(value); // сохранение, чтобы оно уничтожилось при перемещении элементов или grow
        if (size_ == capacity_) grow();

        int hole = size_;
        try {
            for (; hole > index; --hole) {
                relocate(data_ + hole, data_[hole - 1]);
                data_[hole - 1].~T();
            }
            relocate(data_ + index, saved);
        } catch (...) {
            destroy(data_, hole + 1, size_ + 1);
            size_ = hole;
            throw;
        }
        ++size_;
        return index;
    }

    void remove(int index) {
        assert(index >= 0 && index < size_);
        data_[index].~T();
        int hole = index;
        try {
            for (; hole < size_ - 1; ++hole) {
                relocate(data_ + hole, data_[hole + 1]);
                data_[hole + 1].~T();
            }
        } catch (...) {
            destroy(data_, hole + 1, size_);
            size_ = hole;
            throw;
        }
        --size_;
    }

    const T& operator[](int index) const { // константный доступ к элементу массива
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    T& operator[](int index) { // доступ к элементу массива
        assert(index >= 0 && index < size_);
        return data_[index];
    }

    int size() const { return size_; }

    Iterator iterator() { return Iterator(*this, false); }
    ConstIterator iterator() const { return ConstIterator(*this, false); }
    Iterator reverseIterator() { return Iterator(*this, true); }
    ConstIterator reverseIterator() const { return ConstIterator(*this, true); }
};
