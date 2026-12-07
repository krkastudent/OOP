/**
 * @file main.cpp
 * @brief Лабораторная работа №5. Шаблонные функции и классы.
 * @details Реализация кольцевого буфера RingBuffer.
 * Вариант 6.
 */

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <type_traits>
#include <stdexcept>
#include <iomanip>
#include <cstddef>

using namespace std;

/**
 * @brief Общая статистика буферов.
 * @details Хранит максимальную емкость среди всех созданных буферов.
 * inline позволяет определить статическую переменную непосредственно в объявлении.
 */
struct BufferStatistics {
    inline static size_t maxCapacity = 0;
};

/**
 * @brief Шаблон для копирования элементов.
 * @tparam T Тип копируемых данных.
 * @tparam IsTrivial Проверка возможности побайтового копирования.
 */
template <typename T, bool IsTrivial = is_trivially_copyable<T>::value>
struct ElementCopy {
    /**
     * @brief Обычное копирование элемента.
     * @param destination Объект назначения.
     * @param source Исходный объект.
     */
    static void copy(T& destination, const T& source) {
        destination = source;
    }
};

/**
 * @brief Частичная специализация для тривиально копируемых типов.
 * @tparam T Тип данных.
 * @details Использует memcpy для быстрого копирования памяти.
 */
template <typename T>
struct ElementCopy<T, true> {
    /**
     * @brief Копирование элемента через memcpy.
     * @param destination Объект назначения.
     * @param source Исходный объект.
     */
    static void copy(T& destination, const T& source) {
        memcpy(&destination, &source, sizeof(T));
    }
};

/**
 * @brief Шаблонный класс кольцевого буфера.
 * @tparam T Тип хранимых данных.
 * @tparam Capacity Фиксированная емкость буфера.
 * @details При заполнении буфера новый элемент заменяет самый старый.
 */
template <typename T, size_t Capacity>
class RingBuffer {
private:
    static_assert(Capacity > 0, "Размер буфера должен быть больше нуля");

    static_assert(is_arithmetic<T>::value || is_same<T, string>::value, "Данный тип не поддерживается");

    /// Массив для хранения элементов.
    T data[Capacity]{};

    /// Индекс первого элемента.
    size_t head = 0;

    /// Текущее количество элементов.
    size_t count = 0;

    /// Общая максимальная емкость всех буферов.
    inline static size_t& maxCapacity = BufferStatistics::maxCapacity;

    /**
     * @brief Дружественная функция скользящего среднего.
     * @details Получает доступ к закрытым полям класса.
     */
    template <typename U, size_t N>
    friend double movingAverage(const RingBuffer<U, N>& buffer);

public:

    /**
     * @brief Конструктор кольцевого буфера.
     * @details Обновляет максимальную зарегистрированную емкость.
     */
    RingBuffer() {
        if (Capacity > maxCapacity) {
            maxCapacity = Capacity;
        }
    }

    /**
     * @brief Добавление элемента в буфер.
     * @param value Добавляемое значение.
     * @details Если буфер заполнен, заменяется самый старый элемент.
     */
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

    /**
     * @brief Удаление самого старого элемента.
     * @return Удаленное значение.
     * @throws out_of_range Если буфер пуст.
     */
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

    /**
     * @brief Получение первого элемента.
     * @return Ссылка на самый старый элемент.
     * @throws out_of_range Если буфер пуст.
     */
    T& front() {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        return data[head];
    }

    /**
     * @brief Константный доступ к первому элементу.
     * @return Константная ссылка на первый элемент.
     */
    const T& front() const {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        return data[head];
    }

    /**
     * @brief Получение последнего элемента.
     * @return Ссылка на самый новый элемент.
     * @throws out_of_range Если буфер пуст.
     */
    T& back() {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        size_t index = (head + count - 1) % Capacity;
        return data[index];
    }

    /**
     * @brief Константный доступ к последнему элементу.
     * @return Константная ссылка на последний элемент.
     */
    const T& back() const {
        if (count == 0) {
            throw out_of_range("Буфер пуст");
        }

        size_t index = (head + count - 1) % Capacity;
        return data[index];
    }

    /**
     * @brief Получение количества элементов.
     * @return Текущее количество элементов.
     */
    size_t size() const {
        return count;
    }

    /**
     * @brief Проверка пустоты буфера.
     * @return true, если буфер пуст, иначе false.
     */
    bool empty() const {
        return count == 0;
    }

    /**
     * @brief Получение элемента по индексу.
     * @param index Индекс элемента.
     * @return Константная ссылка на элемент.
     * @throws out_of_range Если индекс выходит за границы.
     */
    const T& operator[](size_t index) const {
        if (index >= count) {
            throw out_of_range("Неверный индекс элемента");
        }

        return data[(head + index) % Capacity];
    }

    /**
     * @brief Получение максимальной емкости всех буферов.
     * @return Максимальная зарегистрированная емкость.
     */
    static size_t getMaxCapacity() {
        return maxCapacity;
    }
};

/**
 * @brief Шаблонная функция вывода буфера.
 * @tparam T Тип элементов.
 * @tparam Capacity Емкость буфера.
 * @param buffer Буфер для вывода.
 */
template <typename T, size_t Capacity>
void printBuffer(const RingBuffer<T, Capacity>& buffer) {
    cout << "[ ";

    for (size_t i = 0; i < buffer.size(); ++i) {
        cout << buffer[i] << " ";
    }

    cout << "]" << endl;
}

/**
 * @brief Явная специализация функции вывода для double.
 * @details Выводит вещественные числа с двумя знаками после запятой.
 * @param buffer Буфер вещественных чисел.
 */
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

/**
 * @brief Вычисление скользящего среднего.
 * @tparam U Тип элементов.
 * @tparam N Емкость буфера.
 * @param buffer Исходный кольцевой буфер.
 * @return Среднее арифметическое элементов буфера.
 * @details Доступ к закрытым полям осуществляется благодаря friend.
 */
template <typename U, size_t N>
double movingAverage(const RingBuffer<U, N>& buffer) {

    static_assert(is_arithmetic<U>::value, "Среднее можно вычислить только для чисел");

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

/**
 * @brief Главная функция программы.
 * @details Загружает 10 измерений из файла,
 * проверяет работу кольцевого буфера и выводит результаты.
 * @return 0 при успешном выполнении программы.
 */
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

    cout << "Скользящее среднее: " << movingAverage(temperatures) << endl;

    cout << "\nИзвлеченный элемент: " << temperatures.pop() << endl;

    cout << "Буфер после удаления: ";
    printBuffer(temperatures);

    RingBuffer<int, 8> numbers;

    numbers.push(10);
    numbers.push(20);
    numbers.push(30);

    cout << "\nЦелочисленный буфер: ";
    printBuffer(numbers);

    RingBuffer<string, 3> messages;

    messages.push("Начало");
    messages.push("Работа");
    messages.push("Завершение");

    cout << "Строковый буфер: ";
    printBuffer(messages);

    cout << "\nМаксимальная емкость всех буферов: " << RingBuffer<double, 5>::getMaxCapacity() << endl;

    return 0;
}
