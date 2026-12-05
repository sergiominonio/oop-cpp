#include <iostream>
#include <cstddef>
#include <cassert>
#include <clocale>

// Константи правил R1–R5
constexpr int MIN_SPEED_KMH = 0;
constexpr int MAX_SPEED_KMH = 250;
constexpr int DEFAULT_SPEED_LIMIT_KMH = 90;
constexpr std::ptrdiff_t MIN_DROPOUT_WINDOW = 3;

// Структура результату пошуку найдовшого відрізка перевищення (R3)
struct SpeedingSegment {
    const int* begin;
    const int* end;
};

// Прототипи всіх функцій варіанта 12 вгорі файлу
bool isValidSeries(const int* begin, const int* end);
const int* findFirstOverLimit(const int* begin, const int* end, int limit_kmh);
const int* findMax(const int* begin, const int* end);
SpeedingSegment longestSpeeding(const int* begin, const int* end, int limit_kmh);
int fixDropouts(int* begin, int* end);
void printReport(const int* begin, const int* end, int limit_kmh);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск модульних тестів для всіх рядків підсумкової таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані зі збоями датчика та перевищеннями ліміту
    std::cout << "=== Сценарій 1: Коректний ряд швидкостей (ліміт "
        << DEFAULT_SPEED_LIMIT_KMH << " км/год) ===\n";
    int highway_speeds[] = { 70, 0, 90, 95, 110, 85, 100, 120, 120, 80 };
    constexpr std::ptrdiff_t SERIES_LEN =
        static_cast<std::ptrdiff_t>(sizeof(highway_speeds) / sizeof(*highway_speeds));

    int* begin = highway_speeds;
    int* end = highway_speeds + SERIES_LEN;

    if (isValidSeries(begin, end)) {
        int fixed_count = fixDropouts(begin, end);
        std::cout << "Усунено збоїв датчика (0 між ненульовими сусідами): " << fixed_count << "\n";
        printReport(begin, end, DEFAULT_SPEED_LIMIT_KMH);
    }

    // 3. Сценарій 2: некоректні вхідні дані (перевищення 250 км/год та nullptr)
    std::cout << "\n=== Сценарій 2: Некоректні дані ===\n";
    int invalid_speeds[] = { 85, 260, 95 };
    const int* bad_begin = invalid_speeds;
    const int* bad_end = invalid_speeds + 3;

    if (!isValidSeries(bad_begin, bad_end)) {
        std::cout << "[Помилка R1] Виявлено некоректне значення швидкості поза діапазоном 0..250 км/год.\n";
    }
    if (!isValidSeries(nullptr, bad_end)) {
        std::cout << "[Помилка R1] Передано нульовий вказівник діапазону.\n";
    }

    return 0;
}

// R1. Перевірка коректності ряду [begin, end)
bool isValidSeries(const int* begin, const int* end) {
    if (begin == nullptr || end == nullptr || begin > end) {
        return false;
    }
    for (const int* p = begin; p != end; ++p) {
        if (*p < MIN_SPEED_KMH || *p > MAX_SPEED_KMH) {
            return false;
        }
    }
    return true;
}

// R2 (частина 1). Пошук першого перевищення ліміту; повертає end, якщо не знайдено
const int* findFirstOverLimit(const int* begin, const int* end, int limit_kmh) {
    if (!isValidSeries(begin, end)) {
        return end;
    }
    for (const int* p = begin; p != end; ++p) {
        if (*p > limit_kmh) {
            return p;
        }
    }
    return end;
}

// R2 (частина 2). Пошук першого максимуму; повертає nullptr для порожнього чи некоректного ряду
const int* findMax(const int* begin, const int* end) {
    if (!isValidSeries(begin, end) || begin == end) {
        return nullptr;
    }
    const int* max_ptr = begin;
    for (const int* p = begin + 1; p != end; ++p) {
        if (*p > *max_ptr) {
            max_ptr = p;
        }
    }
    return max_ptr;
}

// R3. Пошук найдовшого відрізка перевищення ліміту (за рівної довжини — перший)
SpeedingSegment longestSpeeding(const int* begin, const int* end, int limit_kmh) {
    if (!isValidSeries(begin, end) || begin == end) {
        return SpeedingSegment{ end, end };
    }

    const int* best_begin = end;
    const int* best_end = end;
    std::ptrdiff_t best_len = 0;

    const int* p = begin;
    while (p != end) {
        if (*p > limit_kmh) {
            const int* cur_begin = p;
            while (p != end && *p > limit_kmh) {
                ++p;
            }
            const int* cur_end = p;
            std::ptrdiff_t cur_len = cur_end - cur_begin;
            if (cur_len > best_len) {
                best_len = cur_len;
                best_begin = cur_begin;
                best_end = cur_end;
            }
        }
        else {
            ++p;
        }
    }

    return SpeedingSegment{ best_begin, best_end };
}

// R4. Заміна на місці значення 0 між двома ненульовими сусідами середнім униз
int fixDropouts(int* begin, int* end) {
    if (!isValidSeries(begin, end) || (end - begin) < MIN_DROPOUT_WINDOW) {
        return 0;
    }

    int replacements_count = 0;
    int* last_inner = end - 1;
    for (int* p = begin + 1; p != last_inner; ++p) {
        const int* prev = p - 1;
        const int* next = p + 1;
        if (*p == 0 && *prev != 0 && *next != 0) {
            *p = (*prev + *next) / 2;
            ++replacements_count;
        }
    }
    return replacements_count;
}

// R5. Виведення звіту з обчисленням усіх індексів через різницю вказівників
void printReport(const int* begin, const int* end, int limit_kmh) {
    if (!isValidSeries(begin, end)) {
        std::cout << "[Помилка] Неможливо сформувати звіт: некоректний діапазон швидкостей.\n";
        return;
    }
    if (begin == end) {
        std::cout << "Ряд швидкостей порожній (0 вимірів).\n";
        return;
    }

    const int* first_over = findFirstOverLimit(begin, end, limit_kmh);
    if (first_over != end) {
        std::cout << "Перше перевищення ліміту (" << limit_kmh << " км/год): індекс "
            << (first_over - begin) << " (значення " << *first_over << " км/год)\n";
    }
    else {
        std::cout << "Перше перевищення ліміту (" << limit_kmh << " км/год): не виявлено\n";
    }

    const int* max_ptr = findMax(begin, end);
    if (max_ptr != nullptr) {
        std::cout << "Перший максимум швидкості: " << *max_ptr
            << " км/год (індекс " << (max_ptr - begin) << ")\n";
    }

    SpeedingSegment seg = longestSpeeding(begin, end, limit_kmh);
    std::ptrdiff_t seg_len = seg.end - seg.begin;
    if (seg_len > 0) {
        std::cout << "Найдовший відрізок перевищення: індекси ["
            << (seg.begin - begin) << ", " << (seg.end - begin)
            << ") (включно " << (seg.begin - begin) << ".." << (seg.end - begin - 1)
            << "), тривалість " << seg_len << " с\n";
    }
    else {
        std::cout << "Найдовший відрізок перевищення: відсутній (тривалість 0 с)\n";
    }
}

// Перевірка всіх рядків таблиці тестів через assert
void runTests() {
    // Рядок 1: Типовий ряд зі збоями та перевищеннями
    int s1[] = { 70, 0, 90, 95, 110, 85, 100, 120, 120, 80 };
    int* b1 = s1;
    int* e1 = s1 + 10;
    assert(isValidSeries(b1, e1));
    assert(fixDropouts(b1, e1) == 1);
    assert(*(b1 + 1) == 80);

    const int* over1 = findFirstOverLimit(b1, e1, 90);
    assert(over1 != e1 && (over1 - b1) == 3 && *over1 == 95);

    const int* max1 = findMax(b1, e1);
    assert(max1 != nullptr && (max1 - b1) == 7 && *max1 == 120);

    SpeedingSegment seg1 = longestSpeeding(b1, e1, 90);
    assert((seg1.begin - b1) == 6 && (seg1.end - b1) == 9 && (seg1.end - seg1.begin) == 3);

    // Рядок 2: Два відрізки однакової довжини -> обирається перший
    const int s2[] = { 100, 105, 80, 110, 115, 70 };
    const int* b2 = s2;
    const int* e2 = s2 + 6;
    SpeedingSegment seg2 = longestSpeeding(b2, e2, 90);
    assert((seg2.begin - b2) == 0 && (seg2.end - b2) == 2 && (seg2.end - seg2.begin) == 2);

    // Рядок 3: Перевищень немає, граничні значення 0 та 250
    const int s3[] = { 0, 60, 90, 250 };
    const int* b3 = s3;
    const int* e3 = s3 + 4;
    assert(isValidSeries(b3, e3));
    assert(findFirstOverLimit(b3, e3, 250) == e3);
    SpeedingSegment seg3 = longestSpeeding(b3, e3, 250);
    assert((seg3.end - seg3.begin) == 0);
    const int* max3 = findMax(b3, e3);
    assert(max3 != nullptr && (max3 - b3) == 3 && *max3 == 250);

    // Рядок 4: Крайові нулі та подвійний нуль не замінюються
    int s4[] = { 0, 80, 0, 100, 0, 0, 120, 0 };
    int* b4 = s4;
    int* e4 = s4 + 8;
    assert(fixDropouts(b4, e4) == 1);
    assert(*(b4 + 0) == 0);
    assert(*(b4 + 2) == 90);
    assert(*(b4 + 4) == 0);
    assert(*(b4 + 5) == 0);
    assert(*(b4 + 7) == 0);

    // Рядок 5: Порожній валідний діапазон [b1, b1)
    assert(isValidSeries(b1, b1));
    assert(findMax(b1, b1) == nullptr);
    assert(findFirstOverLimit(b1, b1, 90) == b1);
    SpeedingSegment empty_seg = longestSpeeding(b1, b1, 90);
    assert((empty_seg.end - empty_seg.begin) == 0);
    assert(fixDropouts(b1, b1) == 0);

    // Рядок 6: Некоректні вказівники (nullptr та begin > end)
    assert(!isValidSeries(nullptr, e1));
    assert(!isValidSeries(b1, nullptr));
    assert(!isValidSeries(b1 + 2, b1));
    assert(findMax(nullptr, e1) == nullptr);
    assert(fixDropouts(nullptr, e1) == 0);

    // Рядок 7: Швидкість поза допустимим діапазоном [0, 250]
    const int bad_low[] = { 80, -1, 100 };
    const int bad_high[] = { 80, 251, 100 };
    assert(!isValidSeries(bad_low, bad_low + 3));
    assert(!isValidSeries(bad_high, bad_high + 3));
}
