#include <iostream>
#include <iomanip>
#include <memory>
#include <optional>
#include <utility>
#include <cmath>
#include <cassert>
#include <clocale>

// Константи правил R1–R5
constexpr int MIN_BUFFER_CAPACITY = 2;
constexpr int MAX_BUFFER_CAPACITY = 64;
constexpr int MIN_LOGICAL_INDEX = 0;
constexpr int MIN_POP_COUNT = 1;

// Структура кільцевого буфера без std::vector (одноосібне володіння через std::unique_ptr)
struct RingBuffer {
    std::unique_ptr<int[]> data = nullptr;
    int capacity = 0;
    int head = 0;
    int size = 0;
    int reallocations = 0;

    RingBuffer() = default;
    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;
    RingBuffer(RingBuffer&&) noexcept = default;
    RingBuffer& operator=(RingBuffer&&) noexcept = default;
};

// Прототипи всіх функцій варіанта 12 вгорі файлу
bool isValidCapacity(int capacity);
void adoptStorage(RingBuffer& buf, std::unique_ptr<int[]> new_storage, int new_cap);
bool init(RingBuffer& buf, int capacity);
bool push(RingBuffer& buf, int value);
bool resize(RingBuffer& buf, int new_cap);
int* at(RingBuffer& buf, int index);
const int* at(const RingBuffer& buf, int index);
int popOldest(RingBuffer& buf, int k);
std::optional<double> mean(const RingBuffer& buf);
void printReport(const RingBuffer& buf);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск модульних тестів для всіх рядків підсумкової таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані (додавання із затиранням, розширення кільця, зняття старих)
    std::cout << "=== Сценарій 1: Коректна робота кільцевого буфера ===\n";
    RingBuffer sensor_buf;
    if (init(sensor_buf, 3)) {
        push(sensor_buf, 18);
        push(sensor_buf, 21);
        push(sensor_buf, 24);
        push(sensor_buf, 29); // Затирає найстаріший показ 18 -> залишаються [21, 24, 29]

        std::cout << "Після 4 вимірів при місткості 3 (найстаріший 18 затерто):\n";
        printReport(sensor_buf);

        // Розширення буфера до 6 елементів із розгортанням кільця
        if (resize(sensor_buf, 6)) {
            push(sensor_buf, 31);
            push(sensor_buf, 27);
            std::cout << "\nПісля розширення до 6 та додавання ще 2 вимірів:\n";
            printReport(sensor_buf);
        }

        // Зняття 2 найстаріших вимірів (21 та 24)
        int removed = popOldest(sensor_buf, 2);
        std::cout << "\nЗнято найстаріших показів: " << removed << "\n";
        printReport(sensor_buf);
    }

    // 3. Сценарій 2: некоректні дані (неприпустима місткість, вихід за межі індексу, порожній буфер)
    std::cout << "\n=== Сценарій 2: Некоректні дані та граничні ситуації ===\n";
    RingBuffer invalid_buf;
    if (!init(invalid_buf, 1)) {
        std::cout << "[Помилка R1] Неприпустима початкова місткість 1 (дозволено 2..64).\n";
    }
    if (!init(invalid_buf, 100)) {
        std::cout << "[Помилка R1] Неприпустима початкова місткість 100 (дозволено 2..64).\n";
    }

    if (!resize(sensor_buf, 65)) {
        std::cout << "[Помилка R2] Неможливо змінити місткість на 65 (перевищено максимум 64).\n";
    }

    const int* out_of_range = at(sensor_buf, 10);
    if (out_of_range == nullptr) {
        std::cout << "[Контроль R3] Звернення за неіснуючим індексом 10 повернуло nullptr.\n";
    }

    popOldest(sensor_buf, 100); // Повне очищення буфера
    auto empty_mean = mean(sensor_buf);
    if (!empty_mean.has_value()) {
        std::cout << "[Контроль R5] Середнє значення для порожнього буфера відсутнє (std::nullopt).\n";
    }

    return 0;
}

// Допоміжна перевірка діапазону місткості (2..64)
bool isValidCapacity(int capacity) {
    return capacity >= MIN_BUFFER_CAPACITY && capacity <= MAX_BUFFER_CAPACITY;
}

// Передача володіння новим блоком пам'яті у структуру (std::unique_ptr за значенням)
void adoptStorage(RingBuffer& buf, std::unique_ptr<int[]> new_storage, int new_cap) {
    buf.data = std::move(new_storage);
    buf.capacity = new_cap;
}

// R1. Ініціалізація буфера з місткістю 2–64
bool init(RingBuffer& buf, int capacity) {
    if (!isValidCapacity(capacity)) {
        buf.data.reset();
        buf.capacity = 0;
        buf.head = 0;
        buf.size = 0;
        buf.reallocations = 0;
        return false;
    }

    auto storage = std::make_unique<int[]>(static_cast<std::size_t>(capacity));
    adoptStorage(buf, std::move(storage), capacity);
    buf.head = 0;
    buf.size = 0;
    buf.reallocations = 0;
    return true;
}

// R2 (частина 1). Додавання елемента; при повному буфері затирає найстаріший
bool push(RingBuffer& buf, int value) {
    if (buf.data == nullptr || buf.capacity <= 0) {
        return false;
    }

    if (buf.size < buf.capacity) {
        int write_idx = (buf.head + buf.size) % buf.capacity;
        buf.data[static_cast<std::size_t>(write_idx)] = value;
        ++buf.size;
    }
    else {
        // Буфер повний: записуємо на місце найстарішого (head) і зсуваємо head
        buf.data[static_cast<std::size_t>(buf.head)] = value;
        buf.head = (buf.head + 1) % buf.capacity;
    }
    return true;
}

// R2 (частина 2). Розгортання кільця в новий блок за порядком від найстарішого
bool resize(RingBuffer& buf, int new_cap) {
    if (buf.data == nullptr || !isValidCapacity(new_cap)) {
        return false;
    }
    if (new_cap == buf.capacity) {
        return true;
    }

    auto new_storage = std::make_unique<int[]>(static_cast<std::size_t>(new_cap));
    int copy_count = (buf.size < new_cap) ? buf.size : new_cap;
    int start_offset = buf.size - copy_count; // При звуженні зберігаємо найсвіжіші покази

    for (int i = 0; i < copy_count; ++i) {
        int old_idx = (buf.head + start_offset + i) % buf.capacity;
        new_storage[static_cast<std::size_t>(i)] = buf.data[static_cast<std::size_t>(old_idx)];
    }

    adoptStorage(buf, std::move(new_storage), new_cap);
    buf.head = 0;
    buf.size = copy_count;
    ++buf.reallocations;
    return true;
}

// R3 (неконстантна версія). Доступ за індексом від найстарішого (0 -> найстаріший)
int* at(RingBuffer& buf, int index) {
    if (buf.data == nullptr || index < MIN_LOGICAL_INDEX || index >= buf.size) {
        return nullptr;
    }
    int phys_idx = (buf.head + index) % buf.capacity;
    return &buf.data[static_cast<std::size_t>(phys_idx)];
}

// R3 (константна версія). Доступ лише для читання
const int* at(const RingBuffer& buf, int index) {
    if (buf.data == nullptr || index < MIN_LOGICAL_INDEX || index >= buf.size) {
        return nullptr;
    }
    int phys_idx = (buf.head + index) % buf.capacity;
    return &buf.data[static_cast<std::size_t>(phys_idx)];
}

// R4. Зняття k найстаріших значень; повертає кількість фактично знятих
int popOldest(RingBuffer& buf, int k) {
    if (buf.data == nullptr || k < MIN_POP_COUNT || buf.size == 0) {
        return 0;
    }

    int removed = (k < buf.size) ? k : buf.size;
    buf.head = (buf.head + removed) % buf.capacity;
    buf.size -= removed;

    if (buf.size == 0) {
        buf.head = 0;
    }
    return removed;
}

// R5 (частина 1). Обчислення середнього як std::optional<double>
std::optional<double> mean(const RingBuffer& buf) {
    if (buf.data == nullptr || buf.size == 0) {
        return std::nullopt;
    }

    long long sum = 0LL;
    for (int i = 0; i < buf.size; ++i) {
        const int* item_ptr = at(buf, i);
        if (item_ptr != nullptr) {
            sum += static_cast<long long>(*item_ptr);
        }
    }
    return static_cast<double>(sum) / static_cast<double>(buf.size);
}

// R5 (частина 2). Друк звіту від найстарішого до найновішого значення
void printReport(const RingBuffer& buf) {
    if (buf.data == nullptr) {
        std::cout << "[Помилка] Буфер не ініціалізовано.\n";
        return;
    }

    std::cout << "Місткість: " << buf.capacity
        << " | Елементів: " << buf.size
        << " | head: " << buf.head
        << " | Перевиділень: " << buf.reallocations << "\n";

    std::cout << "Покази (від найстарішого до найновішого): [";
    for (int i = 0; i < buf.size; ++i) {
        const int* val = at(buf, i);
        if (val != nullptr) {
            std::cout << *val << (i + 1 < buf.size ? ", " : "");
        }
    }
    std::cout << "]\n";

    auto avg = mean(buf);
    if (avg.has_value()) {
        std::cout << std::fixed << std::setprecision(2)
            << "Середнє значення: " << *avg << "\n";
    }
    else {
        std::cout << "Середнє значення: немає даних (порожній буфер)\n";
    }
}

// Перевірка всіх рядків таблиці тестів, меж місткості, порожньої структури та першого перевиділення
void runTests() {
    // Тести 1–3: межі місткості [2..64] та некоректні значення
    RingBuffer b_invalid_low;
    assert(!init(b_invalid_low, 1));
    assert(b_invalid_low.data == nullptr);

    RingBuffer b_invalid_high;
    assert(!init(b_invalid_high, 65));
    assert(b_invalid_high.data == nullptr);

    RingBuffer b_min;
    assert(init(b_min, 2));
    assert(b_min.capacity == 2 && b_min.size == 0 && b_min.head == 0 && b_min.reallocations == 0);

    RingBuffer b_max;
    assert(init(b_max, 64));
    assert(b_max.capacity == 64 && b_max.size == 0 && b_max.head == 0 && b_max.reallocations == 0);

    // Тест 4: порожня структура
    RingBuffer b_empty;
    assert(init(b_empty, 4));
    const RingBuffer& cb_empty = b_empty;
    assert(at(b_empty, 0) == nullptr);
    assert(at(cb_empty, 0) == nullptr);
    assert(popOldest(b_empty, 2) == 0);
    assert(!mean(b_empty).has_value());

    // Тест 5: додавання при повному буфері (затирання найстарішого) та доступ at (неконст. і конст.)
    RingBuffer b_ring;
    assert(init(b_ring, 3));
    assert(push(b_ring, 10));
    assert(push(b_ring, 20));
    assert(push(b_ring, 30));
    assert(push(b_ring, 40)); // Затирає 10 -> залишаються [20, 30, 40], head = 1

    assert(b_ring.size == 3 && b_ring.head == 1);
    assert(at(b_ring, -1) == nullptr);
    assert(at(b_ring, 3) == nullptr);
    assert(*at(b_ring, 0) == 20);
    assert(*at(b_ring, 1) == 30);
    assert(*at(b_ring, 2) == 40);

    *at(b_ring, 0) = 25; // Зміна через неконстантний вказівник
    const RingBuffer& cb_ring = b_ring;
    assert(*at(cb_ring, 0) == 25);

    // Тест 6: перше перевиділення пам'яті та збереження порядку від найстарішого
    RingBuffer b_grow;
    assert(init(b_grow, 2));
    push(b_grow, 100);
    push(b_grow, 200);
    push(b_grow, 300); // Кільце [200, 300], head = 1, reallocations = 0
    assert(b_grow.reallocations == 0);

    assert(resize(b_grow, 4));
    assert(b_grow.capacity == 4 && b_grow.size == 2 && b_grow.head == 0);
    assert(b_grow.reallocations == 1);
    assert(*at(b_grow, 0) == 200);
    assert(*at(b_grow, 1) == 300);
    assert(!resize(b_grow, 65)); // Некоректна нова місткість не змінює буфер
    assert(b_grow.reallocations == 1);

    // Тест 7: зняття k найстаріших значень
    push(b_grow, 400); // Тепер [200, 300, 400]
    assert(popOldest(b_grow, 2) == 2);
    assert(b_grow.size == 1 && *at(b_grow, 0) == 400);
    assert(popOldest(b_grow, 5) == 1);
    assert(b_grow.size == 0 && at(b_grow, 0) == nullptr);
    assert(popOldest(b_grow, 0) == 0);

    // Тест 8: обчислення середнього як std::optional<double>
    RingBuffer b_avg;
    assert(init(b_avg, 4));
    push(b_avg, 10);
    push(b_avg, 20);
    push(b_avg, 35);
    auto avg_val = mean(b_avg);
    assert(avg_val.has_value());
    assert(std::abs(*avg_val - (65.0 / 3.0)) < 1e-6);

    popOldest(b_avg, 3);
    assert(!mean(b_avg).has_value());
}
