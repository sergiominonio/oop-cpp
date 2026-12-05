#include <iostream>
#include <string>
#include <clocale>
#include <cassert>

// R2. Перерахування категорій місць, типів авто та станів
enum class SpotType {
    Regular,
    Compact,
    Electric,
    Accessible
};

enum class Car {
    Regular,
    Compact,
    Electric
};

enum class SpotState {
    Free,
    Reserved,
    Occupied,
    Blocked
};

// Вкладена структура координат та основна структура паркувального місця (R1, model.md)
struct SpotId {
    int level = 1;
    int number = 1;
};

struct Spot {
    SpotId location{};
    SpotType type = SpotType::Regular;
    SpotState state = SpotState::Free;
};

// Прототипи всіх функцій варіанта 12
bool operator==(const SpotId& lhs, const SpotId& rhs);
bool operator==(const Spot& lhs, const Spot& rhs);
Spot createSpot(int level, int number, SpotType type = SpotType::Regular, SpotState state = SpotState::Free);
bool isValidSpot(const Spot& spot);
bool isCompatible(const Spot& spot, Car car, bool has_permit = false);
bool canTransition(SpotState current_state, SpotState next_state);
bool changeSpotState(Spot& spot, SpotState next_state);
std::string formatSpotCode(const Spot& spot);
bool canPark(const Spot& spot, Car car, bool has_permit = false);
std::string toText(SpotType type);
std::string toText(Car car);
std::string toText(SpotState state);
void printSpotStatus(const Spot& spot);
void runTests();

int main() {
    std::setlocale(LC_ALL, "");

    // 1. Запуск модульних тестів для всіх рядків підсумкової таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані, перевірка паркування та переходи станів
    std::cout << "=== Сценарій 1: Коректні дані ===\n";
    Spot spot_underground = createSpot(-2, 17, SpotType::Compact, SpotState::Free);
    printSpotStatus(spot_underground);

    if (canPark(spot_underground, Car::Compact)) {
        std::cout << "Автомобіль " << toText(Car::Compact) << " може зайняти місце "
            << formatSpotCode(spot_underground) << ".\n";
        changeSpotState(spot_underground, SpotState::Occupied);
        printSpotStatus(spot_underground);
    }

    // Звільнення місця та перехід у бронювання
    changeSpotState(spot_underground, SpotState::Free);
    changeSpotState(spot_underground, SpotState::Reserved);
    printSpotStatus(spot_underground);

    // 3. Сценарій 2: некоректні дані та заборонені операції
    std::cout << "\n=== Сценарій 2: Некоректні дані та обмеження ===\n";
    Spot invalid_spot = createSpot(-5, 150, SpotType::Regular, SpotState::Free);
    if (!isValidSpot(invalid_spot)) {
        std::cout << "[Помилка R1] Некоректні координати місця: рівень "
            << invalid_spot.location.level << ", номер "
            << invalid_spot.location.number << ".\n";
    }

    Spot accessible_spot = createSpot(0, 3, SpotType::Accessible, SpotState::Free);
    if (!canPark(accessible_spot, Car::Regular, false)) {
        std::cout << "[Відмова R3] Місце " << formatSpotCode(accessible_spot)
            << " (" << toText(accessible_spot.type)
            << ") недоступне без спеціального дозволу.\n";
    }

    if (!changeSpotState(spot_underground, SpotState::Blocked)) {
        std::cout << "[Відмова R4] Перехід зі стану " << toText(spot_underground.state)
            << " у " << toText(SpotState::Blocked) << " заборонено.\n";
    }

    return 0;
}

bool operator==(const SpotId& lhs, const SpotId& rhs) {
    return lhs.level == rhs.level && lhs.number == rhs.number;
}

bool operator==(const Spot& lhs, const Spot& rhs) {
    return lhs.location == rhs.location &&
        lhs.type == rhs.type &&
        lhs.state == rhs.state;
}

// Створення структури паркувального місця
Spot createSpot(int level, int number, SpotType type, SpotState state) {
    Spot spot;
    spot.location.level = level;
    spot.location.number = number;
    spot.type = type;
    spot.state = state;
    return spot;
}

// R1. Перевірка коректності координат місця: рівень -2..3, номер 1..120
bool isValidSpot(const Spot& spot) {
    const int MIN_LEVEL = -2;
    const int MAX_LEVEL = 3;
    const int MIN_NUMBER = 1;
    const int MAX_NUMBER = 120;

    bool valid_level = (spot.location.level >= MIN_LEVEL && spot.location.level <= MAX_LEVEL);
    bool valid_number = (spot.location.number >= MIN_NUMBER && spot.location.number <= MAX_NUMBER);
    return valid_level && valid_number;
}

// R3. Перевірка сумісності типу автомобіля та паркувального місця (switch без default)
bool isCompatible(const Spot& spot, Car car, bool has_permit) {
    switch (spot.type) {
    case SpotType::Regular:
        switch (car) {
        case Car::Regular:
        case Car::Compact:
        case Car::Electric:
            return true;
        }
        return false;

    case SpotType::Compact:
        switch (car) {
        case Car::Compact:
            return true;
        case Car::Regular:
        case Car::Electric:
            return false;
        }
        return false;

    case SpotType::Electric:
        switch (car) {
        case Car::Electric:
        case Car::Compact:
            return true;
        case Car::Regular:
            return false;
        }
        return false;

    case SpotType::Accessible:
        switch (car) {
        case Car::Regular:
        case Car::Compact:
        case Car::Electric:
            return has_permit;
        }
        return false;
    }
    return false;
}

// R4. Перевірка дозволеності переходу між станами (switch без default)
bool canTransition(SpotState current_state, SpotState next_state) {
    switch (current_state) {
    case SpotState::Free:
        switch (next_state) {
        case SpotState::Reserved:
        case SpotState::Occupied:
        case SpotState::Blocked:
            return true;
        case SpotState::Free:
            return false;
        }
        return false;

    case SpotState::Reserved:
        switch (next_state) {
        case SpotState::Occupied:
        case SpotState::Free:
            return true;
        case SpotState::Reserved:
        case SpotState::Blocked:
            return false;
        }
        return false;

    case SpotState::Occupied:
        switch (next_state) {
        case SpotState::Free:
            return true;
        case SpotState::Reserved:
        case SpotState::Occupied:
        case SpotState::Blocked:
            return false;
        }
        return false;

    case SpotState::Blocked:
        switch (next_state) {
        case SpotState::Free:
            return true;
        case SpotState::Reserved:
        case SpotState::Occupied:
        case SpotState::Blocked:
            return false;
        }
        return false;
    }
    return false;
}

// Зміна стану місця через посилання
bool changeSpotState(Spot& spot, SpotState next_state) {
    if (!canTransition(spot.state, next_state)) {
        return false;
    }
    spot.state = next_state;
    return true;
}

// R5 (частина 1). Форматування номера місця у вигляді «P-2-017»
std::string formatSpotCode(const Spot& spot) {
    std::string padded_number = std::to_string(spot.location.number);
    while (padded_number.size() < 3) {
        padded_number = "0" + padded_number;
    }
    return "P" + std::to_string(spot.location.level) + "-" + padded_number;
}

// R5 (частина 2). Перевірка, чи можна поставити автомобіль на місце
bool canPark(const Spot& spot, Car car, bool has_permit) {
    if (!isValidSpot(spot)) {
        return false;
    }
    if (spot.state != SpotState::Free) {
        return false;
    }
    return isCompatible(spot, car, has_permit);
}

// Текстові подання для всіх перерахувань (switch без default)
std::string toText(SpotType type) {
    switch (type) {
    case SpotType::Regular:
        return "Regular";
    case SpotType::Compact:
        return "Compact";
    case SpotType::Electric:
        return "Electric";
    case SpotType::Accessible:
        return "Accessible";
    }
    return "";
}

std::string toText(Car car) {
    switch (car) {
    case Car::Regular:
        return "Regular";
    case Car::Compact:
        return "Compact";
    case Car::Electric:
        return "Electric";
    }
    return "";
}

std::string toText(SpotState state) {
    switch (state) {
    case SpotState::Free:
        return "Free";
    case SpotState::Reserved:
        return "Reserved";
    case SpotState::Occupied:
        return "Occupied";
    case SpotState::Blocked:
        return "Blocked";
    }
    return "";
}

// Друк поточного стану паркувального місця
void printSpotStatus(const Spot& spot) {
    std::cout << "Місце " << formatSpotCode(spot)
        << " | Тип: " << toText(spot.type)
        << " | Стан: " << toText(spot.state) << "\n";
}

// Модульні тести для всіх 11 рядків підсумкової таблиці
void runTests() {
    // Рядок 1: підземний рівень та форматування «P-2-017»
    Spot s1 = createSpot(-2, 17, SpotType::Compact, SpotState::Free);
    assert(isValidSpot(s1));
    assert(formatSpotCode(s1) == "P-2-017");

    // Рядок 2: граничні координати
    Spot s_max = createSpot(3, 120, SpotType::Regular, SpotState::Free);
    Spot s_zero = createSpot(0, 1, SpotType::Electric, SpotState::Free);
    assert(isValidSpot(s_max) && formatSpotCode(s_max) == "P3-120");
    assert(isValidSpot(s_zero) && formatSpotCode(s_zero) == "P0-001");

    // Рядок 3: некоректні координати
    Spot s_bad_lvl = createSpot(-3, 10);
    Spot s_bad_num = createSpot(1, 121);
    assert(!isValidSpot(s_bad_lvl) && !canPark(s_bad_lvl, Car::Compact));
    assert(!isValidSpot(s_bad_num) && !canPark(s_bad_num, Car::Compact));

    // Рядки 4–6: матриця сумісності для Compact, Regular, Electric
    Spot reg_spot = createSpot(1, 10, SpotType::Regular);
    Spot cmp_spot = createSpot(1, 11, SpotType::Compact);
    Spot elc_spot = createSpot(1, 12, SpotType::Electric);

    assert(isCompatible(cmp_spot, Car::Compact));
    assert(isCompatible(reg_spot, Car::Compact));
    assert(isCompatible(elc_spot, Car::Compact));

    assert(isCompatible(reg_spot, Car::Regular));
    assert(!isCompatible(cmp_spot, Car::Regular));
    assert(!isCompatible(elc_spot, Car::Regular));

    assert(isCompatible(elc_spot, Car::Electric));
    assert(isCompatible(reg_spot, Car::Electric));
    assert(!isCompatible(cmp_spot, Car::Electric));

    // Рядок 7: місце Accessible з дозволом і без дозволу
    Spot acc_spot = createSpot(0, 2, SpotType::Accessible);
    assert(!isCompatible(acc_spot, Car::Regular, false));
    assert(!isCompatible(acc_spot, Car::Compact, false));
    assert(!isCompatible(acc_spot, Car::Electric, false));
    assert(isCompatible(acc_spot, Car::Regular, true));
    assert(isCompatible(acc_spot, Car::Compact, true));
    assert(isCompatible(acc_spot, Car::Electric, true));

    // Рядки 8–10: усі дозволені й заборонені переходи станів та порівняння структур operator==
    Spot state_spot = createSpot(2, 5, SpotType::Regular, SpotState::Free);
    assert(!changeSpotState(state_spot, SpotState::Free));

    assert(changeSpotState(state_spot, SpotState::Reserved));
    assert(state_spot == createSpot(2, 5, SpotType::Regular, SpotState::Reserved));
    assert(!changeSpotState(state_spot, SpotState::Blocked));

    assert(changeSpotState(state_spot, SpotState::Occupied));
    assert(state_spot == createSpot(2, 5, SpotType::Regular, SpotState::Occupied));
    assert(!changeSpotState(state_spot, SpotState::Reserved));

    assert(changeSpotState(state_spot, SpotState::Free));
    assert(state_spot == createSpot(2, 5, SpotType::Regular, SpotState::Free));

    assert(changeSpotState(state_spot, SpotState::Blocked));
    assert(state_spot == createSpot(2, 5, SpotType::Regular, SpotState::Blocked));
    assert(!changeSpotState(state_spot, SpotState::Occupied));

    assert(changeSpotState(state_spot, SpotState::Free));
    assert(state_spot == createSpot(2, 5, SpotType::Regular, SpotState::Free));

    // Перевірка переходу Reserved -> Free
    assert(changeSpotState(state_spot, SpotState::Reserved));
    assert(changeSpotState(state_spot, SpotState::Free));
    assert(state_spot == createSpot(2, 5, SpotType::Regular, SpotState::Free));

    // Рядок 11: комплексна перевірка canPark
    assert(canPark(reg_spot, Car::Regular));
    changeSpotState(reg_spot, SpotState::Occupied);
    assert(!canPark(reg_spot, Car::Regular));
}
