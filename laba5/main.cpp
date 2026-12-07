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

template <typename T, size_t Capacity>
class RingBuffer {
private:

    static_assert(Capacity > 0, "Размер буфера должен быть больше нуля");

    static_assert(is_arithmetic<T>::value || is_same<T, string>::value,
                  "Данный тип не поддерживается");

    T data[Capacity]{};

    size_t head = 0;
    size_t count = 0;

    inline static size_t& maxCapacity = BufferStatistics::maxCapacity;

    template <typename U, size_t N>
    friend double movingAverage(const RingBuffer<U, N>& buffer);

public:

    RingBuffer() {
        if (Capacity > maxCapacity) {
            maxCapacity = Capacity;
        }
    }
};