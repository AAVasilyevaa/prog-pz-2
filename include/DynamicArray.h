#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <typeinfo>
#include <utility>

using namespace std;

template <typename T>
class DynamicArray {
public:
    class Reference {
    public:
        Reference(const Reference&) = default;

        Reference& operator=(const T& value) {
            array_.set(index_, value);
            return *this;
        }

        template <typename Value, enable_if_t<is_integral_v<T> && is_integral_v<Value> && !is_same_v<T, Value>, int> = 0>
        Reference& operator=(Value value) {
            validateValue(value);
            return *this = static_cast<T>(value);
        }

        Reference& operator=(const Reference& other) {
            return *this = other.array_.get(other.index_);
        }

        operator const T&() const {
            return array_.get(index_);
        }

    private:
        friend class DynamicArray;

        Reference(DynamicArray& array, size_t index) : array_(array), index_(index) {}

        DynamicArray& array_;
        size_t index_;
    };

    explicit DynamicArray(size_t size) : data_(nullptr), size_(size) {
        if (size > numeric_limits<size_t>::max() / sizeof(T)) {
            throw bad_alloc();
        }
        data_ = size == 0 ? nullptr : new T[size]{};
    }

    DynamicArray(const DynamicArray& other) : data_(nullptr), size_(other.size_) {
        unique_ptr<T[]> next(other.size_ == 0 ? nullptr : new T[other.size_]{});
        for (size_t i = 0; i < size_; ++i) {
            next[i] = other.data_[i];
        }
        data_ = next.release();
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            DynamicArray copy(other);
            std::swap(data_, copy.data_);
            std::swap(size_, copy.size_);
        }
        return *this;
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)) {}

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = std::exchange(other.data_, nullptr);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }

    ~DynamicArray() {
        delete[] data_;
    }

    size_t size() const noexcept {
        return size_;
    }

    void set(size_t index, const T& value) {
        checkIndex(index);
        validateValue(value);
        data_[index] = value;
    }

    const T& get(size_t index) const {
        checkIndex(index);
        return data_[index];
    }

    Reference operator[](size_t index) {
        checkIndex(index);
        return Reference(*this, index);
    }

    const T& operator[](size_t index) const {
        return get(index);
    }

    bool operator==(const DynamicArray& other) const {
        if (size_ != other.size_) {
            return false;
        }
        for (size_t i = 0; i < size_; ++i) {
            if (!(data_[i] == other.data_[i])) {
                return false;
            }
        }
        return true;
    }

    bool operator!=(const DynamicArray& other) const {
        return !(*this == other);
    }

    T* begin() noexcept {
        return data_;
    }

    T* end() noexcept {
        return size_ == 0 ? data_ : data_ + size_;
    }

    const T* begin() const noexcept {
        return data_;
    }

    const T* end() const noexcept {
        return size_ == 0 ? data_ : data_ + size_;
    }

    void pushBack(const T& value) {
        validateValue(value);
        if (size_ >= numeric_limits<size_t>::max() / sizeof(T)) {
            throw bad_alloc();
        }

        unique_ptr<T[]> next(new T[size_ + 1]{});
        for (size_t i = 0; i < size_; ++i) {
            next[i] = data_[i];
        }
        next[size_] = value;

        delete[] data_;
        data_ = next.release();
        ++size_;
    }

    void add(const DynamicArray& other) {
        *this += other;
    }

    void sub(const DynamicArray& other) {
        *this -= other;
    }

    DynamicArray& operator+=(const DynamicArray& other) {
        return combineWithArray(other, false);
    }

    DynamicArray& operator-=(const DynamicArray& other) {
        return combineWithArray(other, true);
    }

    DynamicArray& operator+=(T value) {
        return combine([value](size_t) -> T { return value; }, false);
    }

    DynamicArray& operator-=(T value) {
        return combine([value](size_t) -> T { return value; }, true);
    }

    double distance(const DynamicArray& other) const {
        if (size_ != other.size_) {
            throw invalid_argument("Arrays must have the same size");
        }
        if constexpr (is_arithmetic_v<T>) {
            long double sum = 0;
            for (size_t i = 0; i < size_; ++i) {
                const long double difference = static_cast<long double>(data_[i])
                    - static_cast<long double>(other.data_[i]);
                sum += difference * difference;
            }
            return static_cast<double>(sqrt(sum));
        } else {
            throw bad_typeid();
        }
    }

    void print(ostream& output) const {
        output << *this;
    }

    friend ostream& operator<<(ostream& output, const DynamicArray& array) {
        output << '[';
        for (size_t i = 0; i < array.size_; ++i) {
            if (i != 0) {
                output << ", ";
            }
            output << array.data_[i];
        }
        return output << ']';
    }

private:
    T* data_;
    size_t size_;

    void checkIndex(size_t index) const {
        if (index >= size_) {
            throw out_of_range("Index is out of range");
        }
    }

    template <typename Value>
    static void validateValue(const Value& value) {
        if constexpr (is_integral_v<Value>) {
            if constexpr (is_signed_v<Value>) {
                if (value < static_cast<Value>(-100) || value > static_cast<Value>(100)) {
                    throw invalid_argument("Integral values must be in range [-100, 100]");
                }
            } else if (value > static_cast<Value>(100)) {
                throw invalid_argument("Integral values must be in range [-100, 100]");
            }
        } else {
            static_cast<void>(value);
        }
    }

    static void checkArithmetic(T left, T right, bool subtract) {
        if constexpr (is_integral_v<T> && !is_same_v<T, bool>) {
            if constexpr (is_unsigned_v<T>) {
                if (subtract ? left < right : left > numeric_limits<T>::max() - right) {
                    throw overflow_error("Arithmetic result is out of range");
                }
            } else if (subtract) {
                if ((right < 0 && left > numeric_limits<T>::max() + right)
                    || (right > 0 && left < numeric_limits<T>::min() + right)) {
                    throw overflow_error("Arithmetic result is out of range");
                }
            } else if ((right > 0 && left > numeric_limits<T>::max() - right)
                || (right < 0 && left < numeric_limits<T>::min() - right)) {
                throw overflow_error("Arithmetic result is out of range");
            }
        } else {
            static_cast<void>(left);
            static_cast<void>(right);
            static_cast<void>(subtract);
        }
    }

    DynamicArray& combineWithArray(const DynamicArray& other, bool subtract) {
        return combine([&other](size_t index) -> T {
            return index < other.size_ ? other.data_[index] : T{};
        }, subtract);
    }

    template <typename RightOperand>
    DynamicArray& combine(RightOperand rightOperand, bool subtract) {
        if constexpr (is_arithmetic_v<T>) {
            for (size_t i = 0; i < size_; ++i) {
                checkArithmetic(data_[i], rightOperand(i), subtract);
            }
            for (size_t i = 0; i < size_; ++i) {
                const T right = rightOperand(i);
                data_[i] = subtract ? data_[i] - right : data_[i] + right;
            }
            return *this;
        } else {
            throw bad_typeid();
        }
    }
};

#endif
