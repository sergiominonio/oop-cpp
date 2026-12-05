#include <iostream>
#include <vector>
#include <string>
#include <optional>
#include <algorithm>
#include <iomanip>
#include <set>
#include <utility>
#include <cassert>
#include <clocale>

// Константи правил R1–R5
constexpr int MIN_EXPERIENCE_YEARS = 0;
constexpr int MAX_EXPERIENCE_YEARS = 50;
constexpr int MIN_TRIP_KM = 1;
constexpr int MAX_TRIP_KM = 1000;
constexpr int MIN_TRIP_MINUTES = 1;
constexpr int MAX_TRIP_MINUTES = 1440;
constexpr int VAN_MIN_EXPERIENCE_YEARS = 3;

constexpr long long RATE_ECONOMY_KOPECKS_PER_MIN = 400LL;
constexpr long long RATE_COMFORT_KOPECKS_PER_MIN = 600LL;
constexpr long long RATE_VAN_KOPECKS_PER_MIN = 900LL;
constexpr long long RATE_DISTANCE_KOPECKS_PER_KM = 500LL;

// Перерахування категорій автомобілів
enum class CarClass {
    Economy,
    Comfort,
    Van
};

// Малі типи-значення (model.md)
struct Date {
    int year;
    int month;
    int day;
};

struct Money {
    long long kopecks;
};

// Сутності предметної області (model.md)
struct Car {
    int id;
    std::string plate;
    CarClass car_class;
    int mileage_km;
};

struct Driver {
    int id;
    std::string name;
    int experience_years;
};

struct Trip {
    int car_id;
    int driver_id;
    Date date;
    int distance_km;
    int duration_min;
};

// Допоміжні структури звітів (R4)
struct ClassMileageStat {
    CarClass car_class;
    int total_km;
};

struct DriverSpendStat {
    int driver_id;
    std::string driver_name;
    Money total_spent;
};

// Прототипи всіх функцій варіанта 12 вгорі файлу
bool operator==(const Date& lhs, const Date& rhs);
bool operator<(const Date& lhs, const Date& rhs);
bool isValidDate(const Date& date);
bool isValidMoney(const Money& money);
bool isValidCar(const Car& car);
bool isValidDriver(const Driver& driver);
bool isValidTripParams(const Trip& trip);

std::optional<Car> findCarById(const std::vector<Car>& cars, int car_id);
std::optional<Driver> findDriverById(const std::vector<Driver>& drivers, int driver_id);
bool hasCarTripOnDate(const std::vector<Trip>& trips, int car_id, const Date& date);
bool canStartTrip(const std::vector<Car>& cars,
    const std::vector<Driver>& drivers,
    const std::vector<Trip>& existing_trips,
    const Trip& candidate_trip);

Money calculateTripCost(CarClass car_class, int distance_km, int duration_min);
bool updateCarMileage(std::vector<Car>& cars, int car_id, int added_km);

std::vector<ClassMileageStat> calcMileageByClass(const std::vector<Car>& cars,
    const std::vector<Trip>& trips);
std::vector<DriverSpendStat> calcDriverSpendingRanking(const std::vector<Car>& cars,
    const std::vector<Driver>& drivers,
    const std::vector<Trip>& trips);
std::vector<std::string> checkIntegrity(const std::vector<Car>& cars,
    const std::vector<Driver>& drivers,
    const std::vector<Trip>& trips);

std::string carClassToString(CarClass car_class);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск модульних тестів для всіх рядків таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані та формування звітів
    std::cout << "=== Сценарій 1: Коректні дані каршерингу ===\n";
    std::vector<Car> cars = {
        {1, "AE1001AA", CarClass::Economy, 15000},
        {2, "AE2002BB", CarClass::Comfort, 8200},
        {3, "AE3003CC", CarClass::Van, 42000}
    };
    std::vector<Driver> drivers = {
        {10, "Олена", 5},
        {20, "Андрій", 2},
        {30, "Богдан", 4}
    };
    std::vector<Trip> trips;

    std::vector<Trip> planned_trips = {
        {1, 10, {2026, 12, 1}, 20, 30},
        {3, 10, {2026, 12, 2}, 50, 40},
        {2, 20, {2026, 12, 1}, 10, 20},
        {2, 30, {2026, 12, 3}, 10, 20}
    };

    for (const auto& t : planned_trips) {
        if (canStartTrip(cars, drivers, trips, t)) {
            auto car_opt = findCarById(cars, t.car_id);
            Money cost = calculateTripCost(car_opt->car_class, t.distance_km, t.duration_min);
            updateCarMileage(cars, t.car_id, t.distance_km);
            trips.push_back(t);
            std::cout << "Поїздку оформлено: авто #" << t.car_id << ", водій #" << t.driver_id
                << ", вартість: " << (cost.kopecks / 100) << "."
                << std::setw(2) << std::setfill('0') << (cost.kopecks % 100)
                << std::setfill(' ') << " грн\n";
        }
    }

    auto issues = checkIntegrity(cars, drivers, trips);
    std::cout << "Помилок цілісності: " << issues.size() << "\n\n";

    std::cout << "Пробіг поїздок за класами авто:\n";
    for (const auto& stat : calcMileageByClass(cars, trips)) {
        std::cout << "- " << carClassToString(stat.car_class) << ": " << stat.total_km << " км\n";
    }

    std::cout << "\nРейтинг витрат водійок і водіїв:\n";
    for (const auto& r : calcDriverSpendingRanking(cars, drivers, trips)) {
        std::cout << "- " << r.driver_name << " (ID " << r.driver_id << "): "
            << (r.total_spent.kopecks / 100) << "."
            << std::setw(2) << std::setfill('0') << (r.total_spent.kopecks % 100)
            << std::setfill(' ') << " грн\n";
    }

    // 3. Сценарій 2: некоректні дані (недостатній стаж для Van, зайнята дата, порушення цілісності)
    std::cout << "\n=== Сценарій 2: Некоректні дані та порушення правил ===\n";
    Trip van_for_novice = { 3, 20, {2026, 12, 4}, 15, 25 }; // Андрій має стаж 2 роки (< 3 для Van)
    if (!canStartTrip(cars, drivers, trips, van_for_novice)) {
        std::cout << "[Відмова R2] Водій #20 не допущений до авто класу Van (потрібен стаж від 3 років).\n";
    }

    Trip busy_car_trip = { 1, 30, {2026, 12, 1}, 12, 15 }; // Авто #1 вже має поїздку 2026-12-01
    if (!canStartTrip(cars, drivers, trips, busy_car_trip)) {
        std::cout << "[Відмова R2] Авто #1 вже зайняте у дату 2026-12-01.\n";
    }

    std::vector<Car> broken_cars = {
        {1, "AE1001AA", CarClass::Economy, -50}, // Від'ємний пробіг
        {1, "AE9999XX", CarClass::Comfort, 100}  // Дублікат ID авто
    };
    auto broken_issues = checkIntegrity(broken_cars, drivers, trips);
    std::cout << "[Перевірка R5] Виявлено порушень цілісності: " << broken_issues.size() << "\n";
    for (const auto& msg : broken_issues) {
        std::cout << "  * " << msg << "\n";
    }

    return 0;
}

// Оператори та валідація малих типів-значень
bool operator==(const Date& lhs, const Date& rhs) {
    return lhs.year == rhs.year && lhs.month == rhs.month && lhs.day == rhs.day;
}

bool operator<(const Date& lhs, const Date& rhs) {
    if (lhs.year != rhs.year) return lhs.year < rhs.year;
    if (lhs.month != rhs.month) return lhs.month < rhs.month;
    return lhs.day < rhs.day;
}

bool isValidDate(const Date& date) {
    if (date.year < 2000 || date.year > 2100) return false;
    if (date.month < 1 || date.month > 12) return false;

    int days_in_month[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool is_leap = (date.year % 4 == 0 && date.year % 100 != 0) || (date.year % 400 == 0);
    if (is_leap) {
        days_in_month[1] = 29;
    }
    return date.day >= 1 && date.day <= days_in_month[date.month - 1];
}

bool isValidMoney(const Money& money) {
    return money.kopecks >= 0LL;
}

// R1. Перевірка коректності сутностей
bool isValidCar(const Car& car) {
    return car.id > 0 && !car.plate.empty() && car.mileage_km >= 0;
}

bool isValidDriver(const Driver& driver) {
    return driver.id > 0 && !driver.name.empty() &&
        driver.experience_years >= MIN_EXPERIENCE_YEARS &&
        driver.experience_years <= MAX_EXPERIENCE_YEARS;
}

bool isValidTripParams(const Trip& trip) {
    return isValidDate(trip.date) &&
        trip.distance_km >= MIN_TRIP_KM && trip.distance_km <= MAX_TRIP_KM &&
        trip.duration_min >= MIN_TRIP_MINUTES && trip.duration_min <= MAX_TRIP_MINUTES;
}

// Пошук авто й особи за ідентифікатором (std::optional)
std::optional<Car> findCarById(const std::vector<Car>& cars, int car_id) {
    for (const auto& car : cars) {
        if (car.id == car_id) {
            return car;
        }
    }
    return std::nullopt;
}

std::optional<Driver> findDriverById(const std::vector<Driver>& drivers, int driver_id) {
    for (const auto& driver : drivers) {
        if (driver.id == driver_id) {
            return driver;
        }
    }
    return std::nullopt;
}

bool hasCarTripOnDate(const std::vector<Trip>& trips, int car_id, const Date& date) {
    for (const auto& trip : trips) {
        if (trip.car_id == car_id && trip.date == date) {
            return true;
        }
    }
    return false;
}

// R2. Перевірка можливості розпочати поїздку
bool canStartTrip(const std::vector<Car>& cars,
    const std::vector<Driver>& drivers,
    const std::vector<Trip>& existing_trips,
    const Trip& candidate_trip) {
    if (!isValidTripParams(candidate_trip)) {
        return false;
    }
    auto car_opt = findCarById(cars, candidate_trip.car_id);
    auto driver_opt = findDriverById(drivers, candidate_trip.driver_id);

    if (!car_opt.has_value() || !driver_opt.has_value()) {
        return false;
    }
    if (!isValidCar(*car_opt) || !isValidDriver(*driver_opt)) {
        return false;
    }
    if (hasCarTripOnDate(existing_trips, candidate_trip.car_id, candidate_trip.date)) {
        return false;
    }
    if (car_opt->car_class == CarClass::Van &&
        driver_opt->experience_years < VAN_MIN_EXPERIENCE_YEARS) {
        return false;
    }
    return true;
}

// R3 (частина 1). Обчислення вартості поїздки в цілих копійках
Money calculateTripCost(CarClass car_class, int distance_km, int duration_min) {
    long long rate_per_min = RATE_ECONOMY_KOPECKS_PER_MIN;
    if (car_class == CarClass::Comfort) {
        rate_per_min = RATE_COMFORT_KOPECKS_PER_MIN;
    }
    else if (car_class == CarClass::Van) {
        rate_per_min = RATE_VAN_KOPECKS_PER_MIN;
    }

    long long total_kopecks = static_cast<long long>(duration_min) * rate_per_min +
        static_cast<long long>(distance_km) * RATE_DISTANCE_KOPECKS_PER_KM;
    return Money{ total_kopecks };
}

// R3 (частина 2). Збільшення пробігу автомобіля на км поїздки
bool updateCarMileage(std::vector<Car>& cars, int car_id, int added_km) {
    if (added_km < MIN_TRIP_KM || added_km > MAX_TRIP_KM) {
        return false;
    }
    for (auto& car : cars) {
        if (car.id == car_id) {
            car.mileage_km += added_km;
            return true;
        }
    }
    return false;
}

// R4 (частина 1). Групування пробігу поїздок за класом автомобіля
std::vector<ClassMileageStat> calcMileageByClass(const std::vector<Car>& cars,
    const std::vector<Trip>& trips) {
    int economy_km = 0;
    int comfort_km = 0;
    int van_km = 0;

    for (const auto& trip : trips) {
        auto car_opt = findCarById(cars, trip.car_id);
        if (!car_opt.has_value()) {
            continue;
        }
        if (car_opt->car_class == CarClass::Economy) {
            economy_km += trip.distance_km;
        }
        else if (car_opt->car_class == CarClass::Comfort) {
            comfort_km += trip.distance_km;
        }
        else if (car_opt->car_class == CarClass::Van) {
            van_km += trip.distance_km;
        }
    }

    return {
        {CarClass::Economy, economy_km},
        {CarClass::Comfort, comfort_km},
        {CarClass::Van, van_km}
    };
}

// R4 (частина 2). Рейтинг осіб за сумою витрат спадно, при рівності — за ім'ям
std::vector<DriverSpendStat> calcDriverSpendingRanking(const std::vector<Car>& cars,
    const std::vector<Driver>& drivers,
    const std::vector<Trip>& trips) {
    std::vector<DriverSpendStat> ranking;
    for (const auto& driver : drivers) {
        long long spent_kopecks = 0LL;
        for (const auto& trip : trips) {
            if (trip.driver_id == driver.id) {
                auto car_opt = findCarById(cars, trip.car_id);
                if (car_opt.has_value()) {
                    spent_kopecks += calculateTripCost(car_opt->car_class,
                        trip.distance_km,
                        trip.duration_min).kopecks;
                }
            }
        }
        ranking.push_back({ driver.id, driver.name, Money{spent_kopecks} });
    }

    // Строгий слабкий порядок для std::sort
    std::sort(ranking.begin(), ranking.end(), [](const DriverSpendStat& a, const DriverSpendStat& b) {
        if (a.total_spent.kopecks != b.total_spent.kopecks) {
            return a.total_spent.kopecks > b.total_spent.kopecks;
        }
        if (a.driver_name != b.driver_name) {
            return a.driver_name < b.driver_name;
        }
        return a.driver_id < b.driver_id;
        });

    return ranking;
}

// R5. Перевірка цілісності бази даних (повертає список виявлених проблем)
std::vector<std::string> checkIntegrity(const std::vector<Car>& cars,
    const std::vector<Driver>& drivers,
    const std::vector<Trip>& trips) {
    std::vector<std::string> problems;

    // 1. Унікальність ID авто та невід'ємний пробіг
    std::set<int> seen_car_ids;
    for (const auto& car : cars) {
        if (!seen_car_ids.insert(car.id).second) {
            problems.push_back("Дублікат ID автомобіля: " + std::to_string(car.id));
        }
        if (car.mileage_km < 0) {
            problems.push_back("Від'ємний пробіг у автомобіля ID " + std::to_string(car.id));
        }
    }

    // 2. Унікальність ID водіїв та коректність стажу
    std::set<int> seen_driver_ids;
    for (const auto& driver : drivers) {
        if (!seen_driver_ids.insert(driver.id).second) {
            problems.push_back("Дублікат ID водія: " + std::to_string(driver.id));
        }
        if (!isValidDriver(driver)) {
            problems.push_back("Некоректні дані водія ID " + std::to_string(driver.id));
        }
    }

    // 3. Посилальна цілісність поїздок та відсутність двох поїздок одного авто в одну дату
    std::set<std::pair<int, Date>> car_date_pairs;
    for (size_t i = 0; i < trips.size(); ++i) {
        const auto& trip = trips[i];
        auto car_opt = findCarById(cars, trip.car_id);
        auto driver_opt = findDriverById(drivers, trip.driver_id);

        if (!car_opt.has_value()) {
            problems.push_back("Поїздка #" + std::to_string(i) + " посилається на неіснуюче авто ID " + std::to_string(trip.car_id));
        }
        if (!driver_opt.has_value()) {
            problems.push_back("Поїздка #" + std::to_string(i) + " посилається на неіснуючого водія ID " + std::to_string(trip.driver_id));
        }
        if (!car_date_pairs.insert({ trip.car_id, trip.date }).second) {
            problems.push_back("Авто ID " + std::to_string(trip.car_id) + " має кілька поїздок в одну дату.");
        }
        if (!isValidTripParams(trip)) {
            problems.push_back("Поїздка #" + std::to_string(i) + " має некоректні параметри дати, км або хвилин.");
        }
        if (car_opt.has_value() && driver_opt.has_value() &&
            car_opt->car_class == CarClass::Van &&
            driver_opt->experience_years < VAN_MIN_EXPERIENCE_YEARS) {
            problems.push_back("Поїздка #" + std::to_string(i) + " порушує вимогу стажу для класу Van.");
        }
    }

    return problems;
}

std::string carClassToString(CarClass car_class) {
    if (car_class == CarClass::Economy) return "Economy";
    if (car_class == CarClass::Comfort) return "Comfort";
    return "Van";
}

// Перевірка всіх рядків таблиці тестів та кожного правила цілісності через assert
void runTests() {
    std::vector<Car> cars = {
        {1, "AE1001AA", CarClass::Economy, 15000},
        {2, "AE2002BB", CarClass::Comfort, 8200},
        {3, "AE3003CC", CarClass::Van, 42000}
    };
    std::vector<Driver> drivers = {
        {10, "Олена", 5},
        {20, "Андрій", 2},
        {30, "Богдан", 4}
    };
    std::vector<Trip> trips = {
        {1, 10, {2026, 12, 1}, 20, 30},
        {3, 10, {2026, 12, 2}, 50, 40},
        {2, 20, {2026, 12, 1}, 10, 20},
        {2, 30, {2026, 12, 3}, 10, 20}
    };

    // Тест 1: пошук за ID (std::optional)
    assert(findCarById(cars, 1).has_value() && findCarById(cars, 1)->plate == "AE1001AA");
    assert(!findCarById(cars, 99).has_value());
    assert(findDriverById(drivers, 10).has_value() && findDriverById(drivers, 10)->name == "Олена");
    assert(!findDriverById(drivers, 99).has_value());

    // Тест 2: валідація меж поїздки (R1)
    assert(isValidTripParams({ 1, 10, {2026, 12, 5}, 20, 30 }));
    assert(!isValidTripParams({ 1, 10, {2026, 12, 5}, 0, 30 }));
    assert(!isValidTripParams({ 1, 10, {2026, 12, 5}, 1001, 30 }));
    assert(!isValidTripParams({ 1, 10, {2026, 12, 5}, 20, 0 }));
    assert(!isValidTripParams({ 1, 10, {2026, 12, 5}, 20, 1441 }));
    assert(!isValidTripParams({ 1, 10, {2026, 2, 30}, 20, 30 })); // Неіснуюча дата

    // Тести 3–5: допуск до поїздки (R2)
    assert(canStartTrip(cars, drivers, trips, { 1, 10, {2026, 12, 5}, 20, 30 }));   // Успіх
    assert(!canStartTrip(cars, drivers, trips, { 1, 10, {2026, 12, 1}, 20, 30 }));  // Зайнята дата
    assert(!canStartTrip(cars, drivers, trips, { 3, 20, {2026, 12, 5}, 20, 30 }));  // Стаж 2 < 3 для Van
    assert(!canStartTrip(cars, drivers, trips, { 99, 10, {2026, 12, 5}, 20, 30 })); // Неіснуюче авто

    // Тест 6: розрахунок вартості в копійках (R3)
    Money cost_eco = calculateTripCost(CarClass::Economy, 20, 30);
    Money cost_van = calculateTripCost(CarClass::Van, 50, 40);
    assert(isValidMoney(cost_eco) && cost_eco.kopecks == 22000LL);
    assert(isValidMoney(cost_van) && cost_van.kopecks == 61000LL);

    // Тест 7: оновлення пробігу авто (R3)
    assert(updateCarMileage(cars, 1, 20));
    assert(findCarById(cars, 1)->mileage_km == 15020);
    assert(!updateCarMileage(cars, 99, 20));

    // Тест 8: групування км за класом авто (R4)
    auto class_stats = calcMileageByClass(cars, trips);
    assert(class_stats.size() == 3);
    assert(class_stats[0].car_class == CarClass::Economy && class_stats[0].total_km == 20);
    assert(class_stats[1].car_class == CarClass::Comfort && class_stats[1].total_km == 20);
    assert(class_stats[2].car_class == CarClass::Van && class_stats[2].total_km == 50);

    // Тест 9: рейтинг витрат за спаданням та нічия за ім'ям (R4)
    auto ranking = calcDriverSpendingRanking(cars, drivers, trips);
    assert(ranking.size() == 3);
    assert(ranking[0].driver_id == 10 && ranking[0].total_spent.kopecks == 83000LL); // Олена
    assert(ranking[1].driver_id == 20 && ranking[1].total_spent.kopecks == 17000LL); // Андрій (алфавіт)
    assert(ranking[2].driver_id == 30 && ranking[2].total_spent.kopecks == 17000LL); // Богдан (алфавіт)

    // Тест 10: цілісність коректної бази (R5)
    assert(checkIntegrity(cars, drivers, trips).empty());

    // Тест 11: окреме порушення для кожного правила цілісності (R5)
    // 11.1. Дублікат ID авто
    auto dup_cars = cars;
    dup_cars.push_back({ 1, "AE7777EE", CarClass::Economy, 500 });
    assert(!checkIntegrity(dup_cars, drivers, trips).empty());

    // 11.2. Дублікат ID водія
    auto dup_drivers = drivers;
    dup_drivers.push_back({ 10, "Марія", 4 });
    assert(!checkIntegrity(cars, dup_drivers, trips).empty());

    // 11.3. Поїздка посилається на неіснуючий запис
    auto bad_ref_trips = trips;
    bad_ref_trips.push_back({ 999, 10, {2026, 12, 10}, 10, 15 });
    assert(!checkIntegrity(cars, drivers, bad_ref_trips).empty());

    // 11.4. Два виїзди одного авто в одну дату
    auto dup_date_trips = trips;
    dup_date_trips.push_back({ 1, 30, {2026, 12, 1}, 15, 20 });
    assert(!checkIntegrity(cars, drivers, dup_date_trips).empty());

    // 11.5. Від'ємний пробіг авто
    auto neg_mileage_cars = cars;
    neg_mileage_cars[0].mileage_km = -10;
    assert(!checkIntegrity(neg_mileage_cars, drivers, trips).empty());
}
