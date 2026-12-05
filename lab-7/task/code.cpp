#include <iostream>
#include <iomanip>
#include <vector>
#include <array>
#include <string>
#include <span>
#include <optional>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cassert>
#include <clocale>

// Константи правил R1–R5
constexpr int DAYS_IN_WEEK = 7;
constexpr int MIN_LOT_CODE = 1;
constexpr int MIN_LOT_CAPACITY = 10;
constexpr int MAX_LOT_CAPACITY = 500;
constexpr int MIN_OCCUPIED_COUNT = 0;
constexpr double UNDERUSED_THRESHOLD_PERCENT = 20.0;
constexpr long long FULL_DAY_THRESHOLD_PERCENT = 90LL;

// Сутність паркінгу (R1)
struct Lot {
    int code;
    std::string address;
    int capacity;
    std::array<int, DAYS_IN_WEEK> occupied;
};

// Прототипи всіх функцій варіанта 12 вгорі файлу
bool areDailyCountsValid(std::span<const int> daily_occupied, int capacity);
bool isValid(const Lot& lot);
bool add(std::vector<Lot>& lots, const Lot& new_lot);

double occupancy(std::span<const int> daily_occupied, int capacity);
double occupancy(const Lot& lot);

int removeUnderused(std::vector<Lot>& lots);
void sortByLoad(std::vector<Lot>& lots);
void sortByCode(std::vector<Lot>& lots);
std::optional<Lot> findLot(const std::vector<Lot>& sorted_lots, int code);

std::array<double, DAYS_IN_WEEK> dayLoad(const std::vector<Lot>& lots);
int fullDays(std::span<const int> daily_occupied, int capacity);
int fullDays(const Lot& lot);

void printReport(const std::vector<Lot>& lots);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск модульних тестів для всіх рядків підсумкової таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані паркінгів, фільтрація, сортування та бінарний пошук
    std::cout << "=== Сценарій 1: Коректна обробка міських паркінгів ===\n";
    std::vector<Lot> city_lots;
    add(city_lots, { 101, "вул. Центральна, 1", 100, {95, 92, 90, 85, 98, 70, 60} });
    add(city_lots, { 105, "пл. Вокзальна, 12", 200, {100, 100, 100, 100, 100, 100, 100} });
    add(city_lots, { 102, "вул. Набережна, 8", 100, {50, 50, 50, 50, 50, 50, 50} });
    add(city_lots, { 109, "пр. Промзона, 9", 100, {15, 18, 12, 10, 19, 14, 10} });

    int removed = removeUnderused(city_lots);
    std::cout << "Видалено малозавантажених паркінгів (< 20%): " << removed << "\n\n";

    sortByLoad(city_lots);
    printReport(city_lots);

    // Пошук за кодом після впорядкування за кодом
    sortByCode(city_lots);
    auto found = findLot(city_lots, 105);
    if (found.has_value()) {
        std::cout << "\nБінарний пошук коду 105: знайдено \"" << found->address
            << "\" (місць: " << found->capacity << ").\n";
    }

    // 3. Сценарій 2: некоректні дані та пошук відсутнього коду
    std::cout << "\n=== Сценарій 2: Некоректні дані та відсутні записи ===\n";
    if (!add(city_lots, { 101, "Дублікат коду", 50, {10, 10, 10, 10, 10, 10, 10} })) {
        std::cout << "[Помилка R1] Відхилено додавання паркінгу з дубльованим кодом 101.\n";
    }
    if (!add(city_lots, { 201, "Малий паркінг", 5, {1, 1, 1, 1, 1, 1, 1} })) {
        std::cout << "[Помилка R1] Відхилено паркінг із некоректною місткістю 5 (дозволено 10..500).\n";
    }
    if (!add(city_lots, { 202, "Переповнений запис", 50, {10, 60, 10, 10, 10, 10, 10} })) {
        std::cout << "[Помилка R1] Відхилено запис, де зайнятість (60) перевищує місткість (50).\n";
    }

    auto missing = findLot(city_lots, 104); // Код між наявними 102 та 105
    if (!missing.has_value()) {
        std::cout << "[Контроль R4] Бінарний пошук проміжного коду 104 повернув std::nullopt.\n";
    }

    return 0;
}

// Допоміжна перевірка послідовності зайнятості через std::span<const int> та std::all_of
bool areDailyCountsValid(std::span<const int> daily_occupied, int capacity) {
    return std::all_of(daily_occupied.begin(), daily_occupied.end(), [capacity](int count) {
        return count >= MIN_OCCUPIED_COUNT && count <= capacity;
        });
}

// R1 (частина 1). Перевірка коректності полів паркінгу
bool isValid(const Lot& lot) {
    bool valid_basic = lot.code >= MIN_LOT_CODE &&
        !lot.address.empty() &&
        lot.capacity >= MIN_LOT_CAPACITY &&
        lot.capacity <= MAX_LOT_CAPACITY;
    return valid_basic && areDailyCountsValid(lot.occupied, lot.capacity);
}

// R1 (частина 2). Додавання паркінгу з перевіркою унікальності коду через std::any_of
bool add(std::vector<Lot>& lots, const Lot& new_lot) {
    if (!isValid(new_lot)) {
        return false;
    }
    bool code_exists = std::any_of(lots.begin(), lots.end(), [&new_lot](const Lot& existing) {
        return existing.code == new_lot.code;
        });
    if (code_exists) {
        return false;
    }
    lots.push_back(new_lot);
    return true;
}

// Обчислення середньої заповненості у відсотках по std::span<const int> через std::accumulate
double occupancy(std::span<const int> daily_occupied, int capacity) {
    if (daily_occupied.empty() || capacity <= 0) {
        return 0.0;
    }
    long long total_occupied = std::accumulate(daily_occupied.begin(), daily_occupied.end(), 0LL);
    double max_possible = static_cast<double>(daily_occupied.size()) * static_cast<double>(capacity);
    return (static_cast<double>(total_occupied) / max_possible) * 100.0;
}

double occupancy(const Lot& lot) {
    return occupancy(lot.occupied, lot.capacity);
}

// R2. Видалення паркінгів із середньою заповненістю < 20% без циклів (erase-remove)
int removeUnderused(std::vector<Lot>& lots) {
    std::size_t initial_size = lots.size();
    auto new_end = std::remove_if(lots.begin(), lots.end(), [](const Lot& lot) {
        return occupancy(lot) < UNDERUSED_THRESHOLD_PERCENT;
        });
    lots.erase(new_end, lots.end());
    return static_cast<int>(initial_size - lots.size());
}

// R3. Сортування: середня заповненість спадно, кількість місць спадно, код зростанням
void sortByLoad(std::vector<Lot>& lots) {
    std::sort(lots.begin(), lots.end(), [](const Lot& a, const Lot& b) {
        long long sum_a = std::accumulate(a.occupied.begin(), a.occupied.end(), 0LL);
        long long sum_b = std::accumulate(b.occupied.begin(), b.occupied.end(), 0LL);

        // Точне порівняння дробів sum_a / cap_a та sum_b / cap_b без похибок округлення
        long long lhs = sum_a * static_cast<long long>(b.capacity);
        long long rhs = sum_b * static_cast<long long>(a.capacity);
        if (lhs != rhs) {
            return lhs > rhs;
        }
        if (a.capacity != b.capacity) {
            return a.capacity > b.capacity;
        }
        return a.code < b.code;
        });
}

// Допоміжне сортування за кодом для підготовки до бінарного пошуку
void sortByCode(std::vector<Lot>& lots) {
    std::sort(lots.begin(), lots.end(), [](const Lot& a, const Lot& b) {
        return a.code < b.code;
        });
}

// R4. Бінарний пошук за кодом у відсортованому за кодом векторі (std::lower_bound)
std::optional<Lot> findLot(const std::vector<Lot>& sorted_lots, int code) {
    auto by_code = [](const Lot& a, const Lot& b) {
        return a.code < b.code;
        };
    if (!std::is_sorted(sorted_lots.begin(), sorted_lots.end(), by_code)) {
        return std::nullopt;
    }

    auto it = std::lower_bound(
        sorted_lots.begin(),
        sorted_lots.end(),
        code,
        [](const Lot& lot, int target_code) {
            return lot.code < target_code;
        }
    );

    if (it != sorted_lots.end() && it->code == code) {
        return *it;
    }
    return std::nullopt;
}

// R5 (частина 1). Середня заповненість у відсотках для кожного дня тижня (стовпці)
std::array<double, DAYS_IN_WEEK> dayLoad(const std::vector<Lot>& lots) {
    std::array<double, DAYS_IN_WEEK> avg_by_day{};
    if (lots.empty()) {
        return avg_by_day;
    }

    double count = static_cast<double>(lots.size());
    for (std::size_t day = 0; day < static_cast<std::size_t>(DAYS_IN_WEEK); ++day) {
        double sum_percent = std::accumulate(
            lots.begin(),
            lots.end(),
            0.0,
            [day](double acc, const Lot& lot) {
                double day_pct = (static_cast<double>(lot.occupied[day]) /
                    static_cast<double>(lot.capacity)) * 100.0;
                return acc + day_pct;
            }
        );
        avg_by_day[day] = sum_percent / count;
    }
    return avg_by_day;
}

// R5 (частина 2). Кількість днів понад 90% для одного паркінгу через std::span<const int> та std::count_if
int fullDays(std::span<const int> daily_occupied, int capacity) {
    if (capacity <= 0) {
        return 0;
    }
    auto count = std::count_if(daily_occupied.begin(), daily_occupied.end(), [capacity](int occ) {
        return static_cast<long long>(occ) * 100LL >
            static_cast<long long>(capacity) * FULL_DAY_THRESHOLD_PERCENT;
        });
    return static_cast<int>(count);
}

int fullDays(const Lot& lot) {
    return fullDays(lot.occupied, lot.capacity);
}

// Друк підсумкового звіту по паркінгах та днях тижня
void printReport(const std::vector<Lot>& lots) {
    if (lots.empty()) {
        std::cout << "Список паркінгів порожній.\n";
        return;
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== Звіт про завантаженість міських паркінгів ===\n";
    std::for_each(lots.begin(), lots.end(), [](const Lot& lot) {
        std::cout << "Код " << std::setw(3) << lot.code
            << " | " << std::left << std::setw(22) << lot.address << std::right
            << " | Місць: " << std::setw(3) << lot.capacity
            << " | Середня заповненість: " << std::setw(6) << occupancy(lot) << "%"
            << " | Днів > 90%: " << fullDays(lot) << "\n";
        });

    const std::array<std::string, DAYS_IN_WEEK> day_names = {
        "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Нд"
    };
    auto weekly = dayLoad(lots);
    std::cout << "\nСередня заповненість по днях тижня:\n";
    for (std::size_t d = 0; d < static_cast<std::size_t>(DAYS_IN_WEEK); ++d) {
        std::cout << "  " << day_names[d] << ": " << weekly[d] << "%\n";
    }
}

// Перевірка всіх рядків таблиці тестів через assert
void runTests() {
    const double EPS = 1e-4;

    // Тест 1: валідація меж [10..500] та зайнятості [0..місць] (R1)
    assert(isValid({ 1, "Межа_мін", 10, {0, 0, 0, 0, 0, 0, 0} }));
    assert(isValid({ 2, "Межа_макс", 500, {500, 500, 500, 500, 500, 500, 500} }));
    assert(!isValid({ 0, "Нульовий код", 50, {10, 10, 10, 10, 10, 10, 10} }));
    assert(!isValid({ 3, "", 50, {10, 10, 10, 10, 10, 10, 10} }));
    assert(!isValid({ 4, "Мало місць", 9, {5, 5, 5, 5, 5, 5, 5} }));
    assert(!isValid({ 5, "Багато місць", 501, {10, 10, 10, 10, 10, 10, 10} }));
    assert(!isValid({ 6, "Від'ємна зайнятість", 50, {-1, 10, 10, 10, 10, 10, 10} }));
    assert(!isValid({ 7, "Перевищення місць", 50, {10, 51, 10, 10, 10, 10, 10} }));

    // Тест 2: додавання та захист від дубліката коду (R1)
    std::vector<Lot> lots;
    assert(add(lots, { 103, "вул. Паркова, 5", 100, {50, 50, 50, 50, 50, 50, 50} }));
    assert(add(lots, { 102, "вул. Набережна, 8", 100, {50, 50, 50, 50, 50, 50, 50} }));
    assert(add(lots, { 105, "пл. Вокзальна, 12", 200, {100, 100, 100, 100, 100, 100, 100} }));
    assert(add(lots, { 101, "вул. Центральна, 1", 100, {95, 92, 90, 85, 98, 70, 60} }));
    assert(!add(lots, { 101, "Дублікат", 100, {10, 10, 10, 10, 10, 10, 10} }));

    // Тест 3: видалення паркінгів із заповненістю < 20% та збереження межі 20.0% (R2)
    assert(add(lots, { 108, "вул. Околиця, 3", 100, {20, 20, 20, 20, 20, 20, 20} })); // рівно 20.00%
    assert(add(lots, { 109, "пр. Промзона, 9", 100, {19, 20, 20, 20, 20, 20, 20} })); // 19.86% < 20%
    assert(removeUnderused(lots) == 1);
    assert(lots.size() == 5);

    // Тест 4: сортування з рівними ключами (заповненість спадно -> місць спадно -> код зростанням) (R3)
    sortByLoad(lots);
    assert(lots[0].code == 101); // 84.29%
    assert(lots[1].code == 105); // 50.00%, 200 місць
    assert(lots[2].code == 102); // 50.00%, 100 місць, код 102
    assert(lots[3].code == 103); // 50.00%, 100 місць, код 103
    assert(lots[4].code == 108); // 20.00%

    // Тест 5: бінарний пошук (наявний код, код між наявними 104, крайні 50 і 200) (R4)
    sortByCode(lots);
    auto found_103 = findLot(lots, 103);
    assert(found_103.has_value() && found_103->address == "вул. Паркова, 5");
    assert(!findLot(lots, 104).has_value()); // Значення між наявними 103 та 105
    assert(!findLot(lots, 50).has_value());  // Менше мінімального коду
    assert(!findLot(lots, 200).has_value()); // Більше максимального коду

    // Тест 6: середня заповненість по днях тижня (стовпці) (R5)
    std::vector<Lot> two_lots = { *findLot(lots, 101), *findLot(lots, 105) };
    auto weekly = dayLoad(two_lots);
    assert(std::abs(weekly[0] - 72.5) < EPS);
    assert(std::abs(weekly[1] - 71.0) < EPS);
    assert(std::abs(weekly[2] - 70.0) < EPS);
    assert(std::abs(weekly[3] - 67.5) < EPS);
    assert(std::abs(weekly[4] - 74.0) < EPS);
    assert(std::abs(weekly[5] - 60.0) < EPS);
    assert(std::abs(weekly[6] - 55.0) < EPS);

    // Тест 7: кількість днів понад 90% для одного паркінгу (90% не рахується) (R5)
    assert(fullDays(*findLot(lots, 101)) == 3);
    assert(fullDays(*findLot(lots, 105)) == 0);

    // Тест 8: порожня колекція паркінгів
    std::vector<Lot> empty_lots;
    assert(removeUnderused(empty_lots) == 0);
    sortByLoad(empty_lots);
    assert(empty_lots.empty());
    assert(!findLot(empty_lots, 101).has_value());
    auto empty_weekly = dayLoad(empty_lots);
    for (double val : empty_weekly) {
        assert(std::abs(val - 0.0) < EPS);
    }
}
