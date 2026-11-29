#include "../include/DynamicArray.h"

#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>

int main() {
    DynamicArray<int> a(3);
    a.set(0, 10);
    a.set(1, 20);
    a.set(2, 30);

    cout << "a = ";
    a.print(cout);
    cout << '\n';
    cout << "a[1] = " << a.get(1) << '\n';

    DynamicArray<int> copy(a);
    copy.set(0, 50);
    copy.pushBack(40);
    cout << "a after copying = ";
    a.print(cout);
    cout << "\ncopy after changing and adding an element = ";
    copy.print(cout);
    cout << '\n';

    DynamicArray<int> b(2);
    b.set(0, 1);
    b.set(1, 2);
    a.add(b);
    cout << "a after add(b) = ";
    a.print(cout);
    cout << ", size: " << a.size() << '\n';

    a.sub(b);
    cout << "a after sub(b) = ";
    a.print(cout);
    cout << ", size: " << a.size() << '\n';

    try {
        a.get(a.size());
    } catch (const out_of_range& error) {
        cout << "Caught out_of_range: " << error.what() << '\n';
    }

    try {
        a.set(0, 101);
    } catch (const invalid_argument& error) {
        cout << "Caught invalid_argument: " << error.what() << '\n';
    }

    try {
        DynamicArray<int> impossible(numeric_limits<size_t>::max());
    } catch (const bad_alloc& error) {
        cout << "Caught bad_alloc: " << error.what() << '\n';
    }

    DynamicArray<int> c(3);
    c.set(0, 13);
    c.set(1, 24);
    c.set(2, 30);
    cout << "a = " << a << '\n';
    cout << "c = " << c << '\n';
    cout << "distance(a, c) = " << a.distance(c) << '\n';

    try {
        a.distance(b);
    } catch (const invalid_argument& error) {
        cout << "Caught invalid_argument for different sizes: " << error.what() << '\n';
    }

    DynamicArray<double> decimals(2);
    decimals.set(0, 125.5);
    decimals.set(1, -2.5);
    cout << "decimals = " << decimals << '\n';

    DynamicArray<string> words(2);
    words.set(0, "hello");
    words.set(1, "cpp");
    cout << "words = " << words << '\n';

    try {
        words.distance(words);
    } catch (const bad_typeid& error) {
        cout << "Caught bad_typeid for non-numeric distance: " << error.what() << '\n';
    }

    cout << "\nPart 4\n";
    a[0] = 15;
    a[1] = a[0];
    const DynamicArray<int>& constA = a;
    cout << "a[0] = " << a[0] << ", const a[1] = " << constA[1] << '\n';

    try {
        a[a.size()] = 0;
    } catch (const out_of_range& error) {
        cout << "Caught out_of_range from operator[]: " << error.what() << '\n';
    }

    try {
        a[0] = 101;
    } catch (const invalid_argument& error) {
        cout << "Caught invalid_argument from operator[]: " << error.what() << '\n';
    }

    DynamicArray<int> same(a);
    cout << boolalpha;
    cout << "a == same: " << (a == same) << '\n';
    cout << "a != c: " << (a != c) << '\n';
    cout << "a != b: " << (a != b) << '\n';

    a += b;
    cout << "a += b: " << a << ", size: " << a.size() << '\n';
    a -= b;
    cout << "a -= b: " << a << ", size: " << a.size() << '\n';
    a += 5;
    cout << "a += 5: " << a << '\n';
    a -= 2;
    cout << "a -= 2: " << a << '\n';

    for (auto& x : a) {
        ++x;
    }
    cout << "a after mutable iteration: " << a << '\n';

    cout << "Const iteration:";
    for (const auto& x : constA) {
        cout << ' ' << x;
    }
    cout << '\n';

    cout << "\nPart 5\n";
    DynamicArray<int> assigned(1);
    DynamicArray<int> second(0);
    assigned = second = a;
    assigned[0] = 99;
    cout << "After chained copy assignment and editing one copy: "
         << assigned << ", " << second << ", original: " << a << '\n';

    const DynamicArray<int>& sameAssigned = assigned;
    assigned = sameAssigned;
    cout << "After copy self-assignment: " << assigned << '\n';

    DynamicArray<int> moved(1);
    const int* secondBuffer = second.begin();
    moved = std::move(second);
    cout << "After move assignment: " << moved
         << ", reused buffer: " << (moved.begin() == secondBuffer)
         << ", source size: " << second.size() << '\n';

    DynamicArray<int>& sameMoved = moved;
    moved = std::move(sameMoved);
    cout << "After move self-assignment: " << moved << '\n';

    const auto showByValue = [](DynamicArray<int> array, const int* sourceBuffer) {
        cout << "Received by value: " << array
             << ", reused buffer: " << (array.begin() == sourceBuffer) << '\n';
    };

    const int* sourceBuffer = moved.begin();
    cout << "Before passing by copy: " << moved << '\n';
    showByValue(moved, sourceBuffer);
    cout << "After passing by copy: " << moved << ", size: " << moved.size() << '\n';
    cout << "Before passing by move: " << moved << '\n';
    showByValue(std::move(moved), sourceBuffer);
    cout << "After passing by move: " << moved << ", size: " << moved.size() << '\n';
}
