#include <iostream>
#include <iomanip>
#include <cmath>
#include <cassert>
#include <clocale>

// Прототипи функцій варіанта 12 (R1–R5) та тестування
bool isValidInput(int length_cm, int width_cm, int height_cm, int windows_count);
long long calcWallAreaCm2(int length_cm, int width_cm, int height_cm, int windows_count);
double calcPaintLiters(long long wall_area_cm2);
int calcPaintCans(double liters);
void printEstimate(int length_cm, int width_cm, int height_cm, int windows_count);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск автоматичних тестів для всіх рядків таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні вхідні дані
    std::cout << "=== Сценарій 1: Коректні дані ===\n";
    printEstimate(400, 300, 250, 2);
    printEstimate(500, 500, 250, 0);

    // 3. Сценарій 2: некоректні вхідні дані та граничні помилки
    std::cout << "=== Сценарій 2: Некоректні дані та нульова/від'ємна площа ===\n";
    printEstimate(99, 300, 250, 1);    // Порушення R1 (довжина < 100 см)
    printEstimate(400, 300, 250, 7);   // Порушення R1 (вікон > 6)
    printEstimate(100, 100, 150, 4);   // Порушення R5 (площа стін == 0 см²)
    printEstimate(100, 100, 100, 6);   // Порушення R5 (площа стін < 0 см²)

    return 0;
}

// R1. Перевірка входу: розміри [100..2000] см, вікна [0..6] шт.
bool isValidInput(int length_cm, int width_cm, int height_cm, int windows_count) {
    const int MIN_DIM_CM = 100;
    const int MAX_DIM_CM = 2000;
    const int MIN_WINDOWS = 0;
    const int MAX_WINDOWS = 6;

    bool valid_dims = (length_cm >= MIN_DIM_CM && length_cm <= MAX_DIM_CM) &&
        (width_cm >= MIN_DIM_CM && width_cm <= MAX_DIM_CM) &&
        (height_cm >= MIN_DIM_CM && height_cm <= MAX_DIM_CM);
    bool valid_windows = (windows_count >= MIN_WINDOWS && windows_count <= MAX_WINDOWS);

    return valid_dims && valid_windows;
}

// R2. Розрахунок площі стін у см²
long long calcWallAreaCm2(int length_cm, int width_cm, int height_cm, int windows_count) {
    const long long WINDOW_AREA_CM2 = 15000LL;
    long long perimeter_cm = 2LL * (static_cast<long long>(length_cm) + static_cast<long long>(width_cm));
    long long gross_area_cm2 = perimeter_cm * static_cast<long long>(height_cm);
    long long windows_area_cm2 = static_cast<long long>(windows_count) * WINDOW_AREA_CM2;

    return gross_area_cm2 - windows_area_cm2;
}

// R3. Розрахунок необхідних літрів фарби для 2 шарів (1 л на 10 м² = 100 000 см² на шар)
double calcPaintLiters(long long wall_area_cm2) {
    if (wall_area_cm2 <= 0) {
        return 0.0;
    }
    const double CM2_PER_M2 = 10000.0;
    const double LITERS_PER_M2_PER_LAYER = 0.1;
    const int LAYERS_COUNT = 2;

    double wall_area_m2 = static_cast<double>(wall_area_cm2) / CM2_PER_M2;
    return wall_area_m2 * LITERS_PER_M2_PER_LAYER * LAYERS_COUNT;
}

// R4. Розрахунок кількості банок по 2.5 л з округленням вгору до цілого
int calcPaintCans(double liters) {
    if (liters <= 0.0) {
        return 0;
    }
    const double CAN_VOLUME_L = 2.5;
    const double EPS = 1e-9;

    return static_cast<int>(std::ceil(liters / CAN_VOLUME_L - EPS));
}

// R5 та друк кошторису
void printEstimate(int length_cm, int width_cm, int height_cm, int windows_count) {
    if (!isValidInput(length_cm, width_cm, height_cm, windows_count)) {
        std::cout << "[Помилка R1] Некоректні вхідні дані: ["
            << length_cm << " см, " << width_cm << " см, "
            << height_cm << " см, вікон: " << windows_count
            << "]. Очікуються розміри 100..2000 см і 0..6 вікон.\n\n";
        return;
    }

    long long area_cm2 = calcWallAreaCm2(length_cm, width_cm, height_cm, windows_count);
    if (area_cm2 <= 0) {
        std::cout << "[Помилка R5] Площа стін не більша за 0 см² ("
            << area_cm2 << " см²) для кімнати ["
            << length_cm << " x " << width_cm << " x " << height_cm
            << " см, вікон: " << windows_count << "].\n\n";
        return;
    }

    double liters = calcPaintLiters(area_cm2);
    int cans = calcPaintCans(liters);
    double area_m2 = static_cast<double>(area_cm2) / 10000.0;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "--- Кошторис фарбування (Варіант 12) ---\n"
        << "Габарити кімнати: " << length_cm << " x " << width_cm << " x " << height_cm << " см\n"
        << "Кількість вікон:  " << windows_count << " шт.\n"
        << "Площа стін:       " << area_cm2 << " см² (" << area_m2 << " м²)\n"
        << "Витрата фарби:    " << liters << " л (у 2 шари)\n"
        << "Кількість банок:  " << cans << " шт. (по 2.5 л)\n\n";
}

// Перевірка всіх 8 рядків підсумкової таблиці
void runTests() {
    const double EPS = 1e-6;

    // Рядок 1: Типова кімната [400, 300, 250, 2]
    assert(isValidInput(400, 300, 250, 2));
    assert(calcWallAreaCm2(400, 300, 250, 2) == 320000LL);
    assert(std::abs(calcPaintLiters(320000LL) - 6.4) < EPS);
    assert(calcPaintCans(6.4) == 3);

    // Рядок 2: Точне кратне банок [500, 500, 250, 0]
    assert(isValidInput(500, 500, 250, 0));
    assert(calcWallAreaCm2(500, 500, 250, 0) == 500000LL);
    assert(std::abs(calcPaintLiters(500000LL) - 10.0) < EPS);
    assert(calcPaintCans(10.0) == 4);

    // Рядок 3: Мінімальні допустимі габарити [100, 100, 100, 0]
    assert(isValidInput(100, 100, 100, 0));
    assert(calcWallAreaCm2(100, 100, 100, 0) == 40000LL);
    assert(std::abs(calcPaintLiters(40000LL) - 0.8) < EPS);
    assert(calcPaintCans(0.8) == 1);

    // Рядок 4: Максимальні допустимі габарити [2000, 2000, 2000, 6]
    assert(isValidInput(2000, 2000, 2000, 6));
    assert(calcWallAreaCm2(2000, 2000, 2000, 6) == 15910000LL);
    assert(std::abs(calcPaintLiters(15910000LL) - 318.2) < EPS);
    assert(calcPaintCans(318.2) == 128);

    // Рядок 5: Гранична нульова площа стін [100, 100, 150, 4]
    assert(isValidInput(100, 100, 150, 4));
    assert(calcWallAreaCm2(100, 100, 150, 4) == 0LL);
    assert(std::abs(calcPaintLiters(0LL) - 0.0) < EPS);
    assert(calcPaintCans(0.0) == 0);

    // Рядок 6: Від'ємна площа стін [100, 100, 100, 6]
    assert(isValidInput(100, 100, 100, 6));
    assert(calcWallAreaCm2(100, 100, 100, 6) == -50000LL);
    assert(std::abs(calcPaintLiters(-50000LL) - 0.0) < EPS);
    assert(calcPaintCans(0.0) == 0);

    // Рядок 7: Некоректний розмір (< 100 см)
    assert(!isValidInput(99, 300, 250, 1));

    // Рядок 8: Некоректні розмір (> 2000 см) та кількість вікон (> 6)
    assert(!isValidInput(400, 2001, 250, 7));
}
