#include "DynamicArray.h"
#include <cassert>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

struct Tracked {
    static inline int live = 0;
    static inline int copiesBeforeThrow = -1;
    int value = 0;

    Tracked() { ++live; }
    Tracked(const Tracked&) = delete;
    ~Tracked() { --live; }

    Tracked& operator=(const Tracked& other) {
        if (copiesBeforeThrow == 0) {
            throw std::runtime_error("copy failed");
        }
        if (copiesBeforeThrow > 0) {
            --copiesBeforeThrow;
        }
        value = other.value;
        return *this;
    }
};

int main() {
    using Array = DynamicArray<std::string>;
    static_assert(std::is_nothrow_move_constructible_v<Array>);
    static_assert(std::is_nothrow_move_assignable_v<Array>);

    Array source(2);
    source[0] = "alpha";
    source[1] = std::string(200, 'b');
    Array destination(1);
    destination[0] = "old value";
    Array third(0);
    assert(&(third = destination = source) == &third);
    assert(third == source && destination == source);
    assert(third.begin() != source.begin() && destination.begin() != source.begin());
    destination[0] = "changed";
    assert(source.get(0) == "alpha" && third.get(0) == "alpha");
    const auto& copyAlias = destination;
    const auto* selfBuffer = destination.begin();
    assert(&(destination = copyAlias) == &destination);
    assert(destination.begin() == selfBuffer && destination.get(0) == "changed");

    const auto* originalBuffer = source.begin();
    Array transferred(std::move(source));
    assert(transferred.begin() == originalBuffer && transferred == third);
    assert(source.size() == 0 && source.begin() == nullptr && source.end() == nullptr);
    source.pushBack("reused");
    assert(source.size() == 1 && source.get(0) == "reused");
    assert(&(destination = std::move(transferred)) == &destination);
    assert(destination.begin() == originalBuffer && destination == third);
    assert(transferred.size() == 0 && transferred.begin() == nullptr);
    auto& moveAlias = destination;
    assert(&(destination = std::move(moveAlias)) == &destination);
    assert(destination.begin() == originalBuffer && destination == third);

    std::vector<Array> container;
    container.reserve(1);
    container.push_back(third);
    assert(container.back() == third && container.back().begin() != third.begin());
    const auto* copiedBuffer = container.front().begin();
    container.push_back(std::move(destination));
    assert(container.front().begin() == copiedBuffer && container.back().begin() == originalBuffer);
    assert(destination.size() == 0 && destination.begin() == nullptr);

    third = transferred;
    assert(third.size() == 0 && third.begin() == nullptr);
    source = std::move(third);
    assert(source.size() == 0 && source.begin() == nullptr);
    Array movedEmpty(std::move(source));
    assert(movedEmpty.size() == 0 && movedEmpty.begin() == nullptr);

    {
        DynamicArray<Tracked> left(1);
        DynamicArray<Tracked> right(2);
        left.begin()->value = 7;
        right.begin()->value = 11;
        const auto* leftBuffer = left.begin();
        Tracked::copiesBeforeThrow = 1;
        try {
            left = right;
            assert(false);
        } catch (const std::runtime_error&) {
            assert(left.begin() == leftBuffer && left.size() == 1 && left.get(0).value == 7);
            assert(right.size() == 2 && right.get(0).value == 11);
            assert(Tracked::live == 3);
        }
        Tracked::copiesBeforeThrow = -1;
        left = right;
        assert(left.size() == 2 && left.begin() != right.begin() && left.get(0).value == 11);
        assert(Tracked::live == 4);
        const auto* rightBuffer = right.begin();
        left = std::move(right);
        assert(left.begin() == rightBuffer && right.begin() == nullptr && right.size() == 0);
        assert(Tracked::live == 2);
    }
    assert(Tracked::live == 0);
}
