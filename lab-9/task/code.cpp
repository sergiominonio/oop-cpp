#include <iostream>
#include <iomanip>
#include <vector>
#include <array>
#include <string>
#include <optional>
#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <cmath>
#include <cassert>
#include <clocale>

// Константи правил R1–R5
constexpr std::size_t DAYS_IN_WEEK = 7;
constexpr int MIN_LOT_CODE = 1;
constexpr int MIN_LOT_CAPACITY = 10;
constexpr int MAX_LOT_CAPACITY = 500;
constexpr int MIN_OCCUPIED_COUNT = 0;
constexpr double UNDERUSED_THRESHOLD_PERCENT = 20.0;
constexpr long long FULL_DAY_THRESHOLD_PERCENT = 90LL;

// R1. Клас запису паркінгу з приватними полями та валідацією в конструкторі
class Lot {
public:
    Lot(int code, std::string address, int capacity, const std::array<int, DAYS_IN_WEEK>& occupied);

    int code() const;
    const std::string& address() const;
    int capacity() const;
    const std::array<int, DAYS_IN_WEEK>& occupied() const;

    double occupancy() const;
    int fullDays() const;
    bool updateCapacity(int new_capacity);

private:
    int code_;
    std::string address_;
    int capacity_;
    std::array<int, DAYS_IN_WEEK> occupied_;
};

// R2–R4. Клас колекції паркінгів з інваріантом унікальності та впорядкованості за кодом
class ParkingNetwork {
public:
    ParkingNetwork() = default;

    bool add(const Lot& lot);
    int removeUnderused();
    std::optional<Lot> findLot(int code) const;
    std::vector<Lot> sortedByLoad() const;
    std::array<double, DAYS_IN_WEEK> dayLoad() const;
    bool updateLotCapacity(int code, int new_capacity);

    const std::vector<Lot>& lots() const;
    std::size_t size() const;
    bool empty() const;
    bool invariantHolds() const;

private:
    std::vector<Lot> lots_;
};

// Прототипи вільних функцій (правило C.4)
void printReport(const ParkingNetwork& network);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск характеризаційних тестів та тестів нових вимог
    runTests();
    std::cout << "Усі модульні та характеризаційні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані, фільтрація, зміна місткості та звіт
    std::cout << "=== Сценарій 1: Коректна робота міської мережі паркінгів ===\n";
    ParkingNetwork network;
    network.add(Lot(105, "пл. Вокзальна, 12", 200, { 100, 100, 100, 100, 100, 100, 100 }));
    network.add(Lot(101, "вул. Центральна, 1", 100, { 95, 92, 90, 85, 98, 70, 60 }));
    network.add(Lot(102, "вул. Набережна, 8", 100, { 50, 50, 50, 50, 50, 50, 50 }));
    network.add(Lot(109, "пр. Промзона, 9", 100, { 15, 18, 12, 10, 19, 14, 10 }));

    int removed = network.removeUnderused();
    std::cout << "Видалено паркінгів із заповненістю < 20%: " << removed << "\n";

    if (network.updateLotCapacity(101, 120)) {
        std::cout << "Місткість паркінгу #101 успішно оновлено до 120 місць.\n";
    }

    auto found = network.findLot(102);
    if (found.has_value()) {
        std::cout << "Бінарний пошук коду 102: знайдено \"" << found->address()
            << "\" (місць: " << found->capacity() << ").\n\n";
    }

    printReport(network);

    // 3. Сценарій 2: некоректні дані та перехоплення винятку конструктора
    std::cout << "\n=== Сценарій 2: Некоректні дані та захист інваріантів ===\n";
    try {
        Lot bad_lot(110, "вул. Помилкова, 5", 50, { 10, 55, 10, 10, 10, 10, 10 });
        network.add(bad_lot);
    }
    catch (const std::invalid_argument& ex) {
        std::cout << "[Перехоплено виняток R1] " << ex.what() << "\n";
    }

    if (!network.add(Lot(101, "Дублікат коду", 80, { 10, 10, 10, 10, 10, 10, 10 }))) {
        std::cout << "[Контроль R2] Відхилено додавання паркінгу з наявним кодом 101.\n";
    }

    if (!network.updateLotCapacity(101, 90)) {
        std::cout << "[Контроль R4] Заборонено зменшення місць паркінгу #101 до 90 (пікова зайнятість 98).\n";
    }

    return 0;
}

// --- Реалізація методів класу Lot ---

Lot::Lot(int code, std::string address, int capacity, const std::array<int, DAYS_IN_WEEK>& occupied)
    : code_(code), address_(std::move(address)), capacity_(capacity), occupied_(occupied) {
    if (code_ < MIN_LOT_CODE) {
        throw std::invalid_argument("Код паркінгу має бути додатним (>= 1).");
    }
    if (address_.empty()) {
        throw std::invalid_argument("Адреса паркінгу не може бути порожньою.");
    }
    if (capacity_ < MIN_LOT_CAPACITY || capacity_ > MAX_LOT_CAPACITY) {
        throw std::invalid_argument("Місткість паркінгу має бути в діапазоні 10–500 місць.");
    }
    bool valid_days = std::all_of(occupied_.begin(), occupied_.end(), [this](int count) {
        return count >= MIN_OCCUPIED_COUNT && count <= capacity_;
        });
    if (!valid_days) {
        throw std::invalid_argument("Зайнятість за кожен день має бути в межах від 0 до місткості.");
    }
}

int Lot::code() const {
    return code_;
}

const std::string& Lot::address() const {
    return address_;
}

int Lot::capacity() const {
    return capacity_;
}

const std::array<int, DAYS_IN_WEEK>& Lot::occupied() const {
    return occupied_;
}

double Lot::occupancy() const {
    long long total_occupied = std::accumulate(occupied_.begin(), occupied_.end(), 0LL);
    double max_possible = static_cast<double>(DAYS_IN_WEEK) * static_cast<double>(capacity_);
    return (static_cast<double>(total_occupied) / max_possible) * 100.0;
}

int Lot::fullDays() const {
    auto count = std::count_if(occupied_.begin(), occupied_.end(), [this](int occ) {
        return static_cast<long long>(occ) * 100LL >
            static_cast<long long>(capacity_) * FULL_DAY_THRESHOLD_PERCENT;
        });
    return static_cast<int>(count);
}

// R4. Зміна кількості місць паркінгу із збереженням інваріанта
bool Lot::updateCapacity(int new_capacity) {
    if (new_capacity < MIN_LOT_CAPACITY || new_capacity > MAX_LOT_CAPACITY) {
        return false;
    }
    bool fits_all_days = std::all_of(occupied_.begin(), occupied_.end(), [new_capacity](int count) {
        return count <= new_capacity;
        });
    if (!fits_all_days) {
        return false;
    }
    capacity_ = new_capacity;
    return true;
}

// --- Реалізація методів класу ParkingNetwork ---

// R2. Впорядковане додавання із захистом від дублікатів коду
bool ParkingNetwork::add(const Lot& lot) {
    auto it = std::lower_bound(
        lots_.begin(),
        lots_.end(),
        lot.code(),
        [](const Lot& existing, int target_code) {
            return existing.code() < target_code;
        }
    );
    if (it != lots_.end() && it->code() == lot.code()) {
        return false;
    }
    lots_.insert(it, lot);
    return true;
}

// Видалення паркінгів із середньою заповненістю < 20% без порушення порядку кодів
int ParkingNetwork::removeUnderused() {
    std::size_t initial_size = lots_.size();
    auto new_end = std::remove_if(lots_.begin(), lots_.end(), [](const Lot& lot) {
        return lot.occupancy() < UNDERUSED_THRESHOLD_PERCENT;
        });
    lots_.erase(new_end, lots_.end());
    return static_cast<int>(initial_size - lots_.size());
}

// R2. Бінарний пошук за кодом без вимог до викликача
std::optional<Lot> ParkingNetwork::findLot(int code) const {
    auto it = std::lower_bound(
        lots_.begin(),
        lots_.end(),
        code,
        [](const Lot& lot, int target_code) {
            return lot.code() < target_code;
        }
    );
    if (it != lots_.end() && it->code() == code) {
        return *it;
    }
    return std::nullopt;
}

// Копія списку, відсортована за навантаженням (спадно -> місць спадно -> код зростанням)
std::vector<Lot> ParkingNetwork::sortedByLoad() const {
    std::vector<Lot> result = lots_;
    std::sort(result.begin(), result.end(), [](const Lot& a, const Lot& b) {
        const auto& occ_a = a.occupied();
        const auto& occ_b = b.occupied();
        long long sum_a = std::accumulate(occ_a.begin(), occ_a.end(), 0LL);
        long long sum_b = std::accumulate(occ_b.begin(), occ_b.end(), 0LL);

        long long lhs = sum_a * static_cast<long long>(b.capacity());
        long long rhs = sum_b * static_cast<long long>(a.capacity());
        if (lhs != rhs) {
            return lhs > rhs;
        }
        if (a.capacity() != b.capacity()) {
            return a.capacity() > b.capacity();
        }
        return a.code() < b.code();
        });
    return result;
}

// Середня заповненість у відсотках для кожного дня тижня
std::array<double, DAYS_IN_WEEK> ParkingNetwork::dayLoad() const {
    std::array<double, DAYS_IN_WEEK> avg_by_day{};
    if (lots_.empty()) {
        return avg_by_day;
    }

    double count = static_cast<double>(lots_.size());
    for (std::size_t day = 0; day < DAYS_IN_WEEK; ++day) {
        double sum_percent = std::accumulate(
            lots_.begin(),
            lots_.end(),
            0.0,
            [day](double acc, const Lot& lot) {
                double day_pct = (static_cast<double>(lot.occupied()[day]) /
                    static_cast<double>(lot.capacity())) * 100.0;
                return acc + day_pct;
            }
        );
        avg_by_day[day] = sum_percent / count;
    }
    return avg_by_day;
}

// R4. Делегована зміна кількості місць за кодом паркінгу
bool ParkingNetwork::updateLotCapacity(int code, int new_capacity) {
    auto it = std::lower_bound(
        lots_.begin(),
        lots_.end(),
        code,
        [](const Lot& lot, int target_code) {
            return lot.code() < target_code;
        }
    );
    if (it == lots_.end() || it->code() != code) {
        return false;
    }
    return it->updateCapacity(new_capacity);
}

const std::vector<Lot>& ParkingNetwork::lots() const {
    return lots_;
}

std::size_t ParkingNetwork::size() const {
    return lots_.size();
}

bool ParkingNetwork::empty() const {
    return lots_.empty();
}

// R2. Перевірка інваріанта класу ParkingNetwork та всіх записів Lot
bool ParkingNetwork::invariantHolds() const {
    for (std::size_t i = 0; i < lots_.size(); ++i) {
        const Lot& cur = lots_[i];
        if (cur.code() < MIN_LOT_CODE || cur.address().empty() ||
            cur.capacity() < MIN_LOT_CAPACITY || cur.capacity() > MAX_LOT_CAPACITY) {
            return false;
        }
        const auto& occ = cur.occupied();
        bool valid_days = std::all_of(occ.begin(), occ.end(), [&cur](int count) {
            return count >= MIN_OCCUPIED_COUNT && count <= cur.capacity();
            });
        if (!valid_days) {
            return false;
        }
        if (i > 0 && lots_[i - 1].code() >= cur.code()) {
            return false;
        }
    }
    return true;
}

// --- Вільна функція друку звіту (правило C.4) ---

void printReport(const ParkingNetwork& network) {
    if (network.empty()) {
        std::cout << "Список паркінгів порожній.\n";
        return;
    }

    auto ordered = network.sortedByLoad();
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== Звіт про завантаженість паркінгів (за спаданням навантаження) ===\n";
    std::for_each(ordered.begin(), ordered.end(), [](const Lot& lot) {
        std::cout << "Код " << std::setw(3) << lot.code()
            << " | " << std::left << std::setw(22) << lot.address() << std::right
            << " | Місць: " << std::setw(3) << lot.capacity()
            << " | Середня заповненість: " << std::setw(6) << lot.occupancy() << "%"
            << " | Днів > 90%: " << lot.fullDays() << "\n";
        });

    const std::array<std::string, DAYS_IN_WEEK> day_names = {
        "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Нд"
    };
    auto weekly = network.dayLoad();
    std::cout << "\nСередня заповненість по днях тижня:\n";
    for (std::size_t d = 0; d < DAYS_IN_WEEK; ++d) {
        std::cout << "  " << day_names[d] << ": " << weekly[d] << "%\n";
    }
}

// --- Характеризаційні тести та перевірка інваріантів ---

void runTests() {
    const double EPS = 1e-4;

    // Тест 1: межі конструктора Lot (місць 10 і 500, зайнятість 0 і місткість, код 1)
    Lot min_lot(1, "Межа_мін", 10, { 0, 0, 0, 0, 0, 0, 0 });
    Lot max_lot(2, "Межа_макс", 500, { 500, 500, 500, 500, 500, 500, 500 });
    assert(min_lot.code() == 1 && min_lot.capacity() == 10 && min_lot.address() == "Межа_мін");
    assert(max_lot.code() == 2 && max_lot.capacity() == 500);

    // Тест 2: викидання std::invalid_argument для некоректних параметрів конструктора Lot
    auto expectInvalidArg = [](int code, const std::string& addr, int cap, const std::array<int, 7>& occ) {
        bool thrown = false;
        try {
            Lot invalid(code, addr, cap, occ);
            (void)invalid;
        }
        catch (const std::invalid_argument&) {
            thrown = true;
        }
        assert(thrown);
        };

    expectInvalidArg(0, "Нульовий код", 50, { 10, 10, 10, 10, 10, 10, 10 });
    expectInvalidArg(-5, "Від'ємний код", 50, { 10, 10, 10, 10, 10, 10, 10 });
    expectInvalidArg(3, "", 50, { 10, 10, 10, 10, 10, 10, 10 });
    expectInvalidArg(4, "Мало місць", 9, { 5, 5, 5, 5, 5, 5, 5 });
    expectInvalidArg(5, "Багато місць", 501, { 10, 10, 10, 10, 10, 10, 10 });
    expectInvalidArg(6, "Від'ємна зайнятість", 50, { -1, 10, 10, 10, 10, 10, 10 });
    expectInvalidArg(7, "Перевищення місць", 50, { 10, 51, 10, 10, 10, 10, 10 });

    // Тест 3 і 4: впорядковане додавання, захист від дубліката коду та перевірка invariantHolds()
    ParkingNetwork net;
    assert(net.invariantHolds());

    assert(net.add(Lot(103, "вул. Паркова, 5", 100, { 50, 50, 50, 50, 50, 50, 50 })));
    assert(net.invariantHolds());
    assert(net.add(Lot(102, "вул. Набережна, 8", 100, { 50, 50, 50, 50, 50, 50, 50 })));
    assert(net.invariantHolds());
    assert(net.add(Lot(105, "пл. Вокзальна, 12", 200, { 100, 100, 100, 100, 100, 100, 100 })));
    assert(net.invariantHolds());
    assert(net.add(Lot(101, "вул. Центральна, 1", 100, { 95, 92, 90, 85, 98, 70, 60 })));
    assert(net.invariantHolds());
    assert(!net.add(Lot(101, "Дублікат", 100, { 10, 10, 10, 10, 10, 10, 10 })));
    assert(net.invariantHolds());

    // Перевірка постійної впорядкованості за кодом у мережі
    assert(net.size() == 4);
    assert(net.lots()[0].code() == 101);
    assert(net.lots()[1].code() == 102);
    assert(net.lots()[2].code() == 103);
    assert(net.lots()[3].code() == 105);

    // Тест 5: видалення паркінгів із заповненістю < 20% та збереження межі 20.0%
    assert(net.add(Lot(108, "вул. Околиця, 3", 100, { 20, 20, 20, 20, 20, 20, 20 })));
    assert(net.invariantHolds());
    assert(net.add(Lot(109, "пр. Промзона, 9", 100, { 19, 20, 20, 20, 20, 20, 20 })));
    assert(net.invariantHolds());
    assert(net.removeUnderused() == 1);
    assert(net.invariantHolds());
    assert(net.size() == 5);

    // Тест 6: сортування за навантаженням повертає копію без порушення порядку кодів у мережі
    auto by_load = net.sortedByLoad();
    assert(by_load[0].code() == 101); // 84.29%
    assert(by_load[1].code() == 105); // 50.00%, 200 місць
    assert(by_load[2].code() == 102); // 50.00%, 100 місць, код 102
    assert(by_load[3].code() == 103); // 50.00%, 100 місць, код 103
    assert(by_load[4].code() == 108); // 20.00%
    assert(net.lots()[0].code() == 101 && net.lots()[4].code() == 108);

    // Тест 7: бінарний пошук без підготовки (наявний, проміжний 104, крайні 50 і 200)
    auto found_103 = net.findLot(103);
    assert(found_103.has_value() && found_103->address() == "вул. Паркова, 5");
    assert(!net.findLot(104).has_value());
    assert(!net.findLot(50).has_value());
    assert(!net.findLot(200).has_value());

    // Тест 8: середня заповненість по днях тижня (стовпці)
    ParkingNetwork two_lots;
    two_lots.add(*net.findLot(101));
    two_lots.add(*net.findLot(105));
    auto weekly = two_lots.dayLoad();
    assert(std::abs(weekly[0] - 72.5) < EPS);
    assert(std::abs(weekly[1] - 71.0) < EPS);
    assert(std::abs(weekly[2] - 70.0) < EPS);
    assert(std::abs(weekly[3] - 67.5) < EPS);
    assert(std::abs(weekly[4] - 74.0) < EPS);
    assert(std::abs(weekly[5] - 60.0) < EPS);
    assert(std::abs(weekly[6] - 55.0) < EPS);

    // Тест 9: кількість днів понад 90% для одного паркінгу (90% не входить)
    assert(net.findLot(101)->fullDays() == 3);
    assert(net.findLot(105)->fullDays() == 0);

    // Тест 10: операції на порожній колекції
    ParkingNetwork empty_net;
    assert(empty_net.invariantHolds());
    assert(empty_net.removeUnderused() == 0);
    assert(empty_net.invariantHolds());
    assert(!empty_net.findLot(101).has_value());
    auto empty_weekly = empty_net.dayLoad();
    for (double val : empty_weekly) {
        assert(std::abs(val - 0.0) < EPS);
    }

    // Тест 11 і 12: нова операція зміни кількості місць (R4) та перевірка invariantHolds()
    // Для Lot 101 максимальна денна зайнятість становить 98 місць
    assert(net.updateLotCapacity(101, 98)); // Допустиме зменшення до граничного значення 98
    assert(net.invariantHolds());
    assert(net.findLot(101)->capacity() == 98);

    assert(!net.updateLotCapacity(101, 97)); // Заборонено: у п'ятницю зайнято 98 > 97
    assert(net.invariantHolds());
    assert(net.findLot(101)->capacity() == 98);

    assert(net.updateLotCapacity(101, 150)); // Допустиме збільшення до 150
    assert(net.invariantHolds());
    assert(net.findLot(101)->capacity() == 150);

    assert(!net.updateLotCapacity(101, 9));   // Порушення нижньої межі 10 місць
    assert(!net.updateLotCapacity(101, 501)); // Порушення верхньої межі 500 місць
    assert(!net.updateLotCapacity(999, 100)); // Неіснуючий код паркінгу
    assert(net.invariantHolds());
}
