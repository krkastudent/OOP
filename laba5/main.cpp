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

    static_assert(is_arithmetic<T>::value || is_same<T, string>::value, "Данный тип не поддерживается");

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

    void push(const T& value) {
        size_t index;

        if (count < Capacity) {
            index = (head + count) % Capacity;
            ++count;
        }
        else {
            index = head;
            head = (head + 1) % Capacity;
        }

        ElementCopy<T>::copy(data[index], value);
    }

    T pop() {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        T result{};
        ElementCopy<T>::copy(result, data[head]);

        head = (head + 1) % Capacity;
        --count;

        return result;
    }

    T& front() {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        return data[head];
    }

    const T& front() const {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        return data[head];
    }

    T& back() {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        size_t index = (head + count - 1) % Capacity;
        return data[index];
    }

    const T& back() const {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        size_t index = (head + count - 1) % Capacity;
        return data[index];
    }

    size_t size() const {
        return count;
    }

    bool empty() const {
        return count == 0;
    }

    const T& operator[](size_t index) const {
        if (index >= count) {
            throw out_of_range("Неверный индекс элемента");
        }

        return data[(head + index) % Capacity];
    }

    static size_t getMaxCapacity() {
        return maxCapacity;
    }
};

template <typename T, size_t Capacity>
void printBuffer(const RingBuffer<T, Capacity>& buffer) {
    cout << "[ ";

    for (size_t i = 0; i < buffer.size(); ++i) {
        cout << buffer[i] << " ";
    }

    cout << "]" << endl;
}

template <>
void printBuffer<double, 5>(const RingBuffer<double, 5>& buffer) {
    cout << "[ ";

    for (size_t i = 0; i < buffer.size(); ++i) {
        cout << fixed << setprecision(2) << buffer[i] << " ";
    }

    cout << "]" << endl;

    cout.unsetf(ios::fixed);
    cout << setprecision(6);
}

template <typename U, size_t N>
double movingAverage(const RingBuffer<U, N>& buffer) {

    static_assert(is_arithmetic<U>::value,
                  "Среднее можно вычислить только для чисел");

    if (buffer.count == 0) {
        return 0.0;
    }

    double sum = 0;

    for (size_t i = 0; i < buffer.count; ++i) {
        size_t index = (buffer.head + i) % N;

        sum += static_cast<double>(buffer.data[index]);
    }

    return sum / buffer.count;
}

int main() {
    RingBuffer<double, 5> temperatures;

    ifstream file("data.txt");

    if (!file.is_open()) {
        cout << "Не удалось открыть файл data.txt" << endl;
        return 1;
    }

    double value;
    int loaded = 0;

    while (loaded < 10 && file >> value) {
        temperatures.push(value);
        ++loaded;
    }

    file.close();

    if (loaded != 10) {
        cout << "В файле должно быть 10 числовых значений" << endl;
        return 1;
    }

    cout << "Загружено значений: " << loaded << endl;

    cout << "\nПоследние пять измерений: ";
    printBuffer(temperatures);

    cout << "Первый элемент: " << temperatures.front() << endl;
    cout << "Последний элемент: " << temperatures.back() << endl;

    cout << "Скользящее среднее: "
         << movingAverage(temperatures) << endl;

    cout << "\nИзвлеченный элемент: "
         << temperatures.pop() << endl;

    cout << "Буфер после pop(): ";
    printBuffer(temperatures);

    RingBuffer<int, 8> numbers;

    numbers.push(10);
    numbers.push(20);
    numbers.push(30);

    cout << "\nЦелочисленный буфер: ";
    printBuffer(numbers);

    RingBuffer<string, 3> messages;

    messages.push("Start");
    messages.push("Working");
    messages.push("Finish");

    cout << "Строковый буфер: ";
    printBuffer(messages);

    cout << "\nМаксимальная емкость всех буферов: "
         << RingBuffer<double, 5>::getMaxCapacity() << endl;

    return 0;
}