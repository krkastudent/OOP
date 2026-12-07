#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <type_traits>
#include <stdexcept>
#include <iomanip>

using namespace std;

struct BufferStatistics {
    inline static size_t maxCapacity = 0;
};

template <typename T, bool IsTrivial = is_trivially_copyable<T>::value>
struct ElementCopy {
    static void copy(T& destination, const T& source) {
        destination = source;
    }
};

template <typename T>
struct ElementCopy<T, true> {
    static void copy(T& destination, const T& source) {
        memcpy(&destination, &source, sizeof(T));
    }
};