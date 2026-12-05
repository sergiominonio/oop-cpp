#include <iostream>
#include <string>
#include <utility>
#include <cassert>
#include <clocale>

// Прототипи всіх функцій варіанта 12 (значення за замовчуванням лише тут)
bool isValidDiskCount(int disks_count);
void swapPegNames(std::string& first_peg, std::string& second_peg);
long long countHanoiMoves(int disks_count);
int nextMoveNumber(bool reset = false);
void printMove(const std::string& from_peg, const std::string& to_peg, const std::string& separator = " → ");
void printHanoiMoves(int disks_count, const std::string& from_peg, const std::string& to_peg, const std::string& aux_peg);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Виклик модульних тестів для всіх рядків таблиці
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: коректні дані (прямий та зворотний порядок для n = 3)
    std::cout << "=== Сценарій 1: Коректні дані (n = 3) ===\n";
    int valid_disks = 3;
    std::string start_peg = "A";
    std::string aux_peg = "B";
    std::string end_peg = "C";

    if (isValidDiskCount(valid_disks)) {
        std::cout << "Прямий порядок (" << start_peg << " → " << end_peg
            << "), усього ходів: " << countHanoiMoves(valid_disks) << "\n";
        nextMoveNumber(true);
        printHanoiMoves(valid_disks, start_peg, end_peg, aux_peg);

        // Зворотний порядок за допомогою обміну назв стрижнів через посилання (R2)
        swapPegNames(start_peg, end_peg);
        std::cout << "\nЗворотний порядок після обміну назв (" << start_peg << " → " << end_peg
            << "), усього ходів: " << countHanoiMoves(valid_disks) << "\n";
        nextMoveNumber(true);
        printHanoiMoves(valid_disks, start_peg, end_peg, aux_peg);
    }

    // 3. Сценарій 2: некоректні дані (n = 0 та n = 11)
    std::cout << "\n=== Сценарій 2: Некоректні дані ===\n";
    int invalid_inputs[2] = { 0, 11 };
    for (int disks : invalid_inputs) {
        if (!isValidDiskCount(disks)) {
            std::cout << "[Помилка R1] Некоректна кількість дисків: " << disks
                << ". Допустимий діапазон: від 1 до 10.\n";
        }
    }

    return 0;
}

// R1. Перевірка входу: кількість дисків від 1 до 10
bool isValidDiskCount(int disks_count) {
    const int MIN_DISKS = 1;
    const int MAX_DISKS = 10;
    return disks_count >= MIN_DISKS && disks_count <= MAX_DISKS;
}

// R2. Обмін назв двох стрижнів через посилання
void swapPegNames(std::string& first_peg, std::string& second_peg) {
    std::swap(first_peg, second_peg);
}

// R5 (частина 2). Окрема чиста рекурсивна функція підрахунку кількості ходів
long long countHanoiMoves(int disks_count) {
    if (disks_count <= 0) {
        return 0LL;
    }
    if (disks_count == 1) {
        return 1LL; // Явний базовий випадок
    }
    return 2LL * countHanoiMoves(disks_count - 1) + 1LL;
}

// R4. Порядковий номер ходу, що зростає з 1 (локальна статична змінна)
int nextMoveNumber(bool reset) {
    static int move_number = 0;
    if (reset) {
        move_number = 0;
        return 0;
    }
    ++move_number;
    return move_number;
}

// R3. Друк одного ходу у форматі за замовчуванням «A → C»
void printMove(const std::string& from_peg, const std::string& to_peg, const std::string& separator) {
    int step = nextMoveNumber();
    std::cout << step << ". " << from_peg << separator << to_peg << "\n";
}

// R5 (частина 1). Рекурсивна функція друку ходів для n дисків
void printHanoiMoves(int disks_count, const std::string& from_peg, const std::string& to_peg, const std::string& aux_peg) {
    if (disks_count <= 0) {
        return;
    }
    if (disks_count == 1) {
        printMove(from_peg, to_peg); // Явний базовий випадок
        return;
    }
    printHanoiMoves(disks_count - 1, from_peg, aux_peg, to_peg);
    printMove(from_peg, to_peg);
    printHanoiMoves(disks_count - 1, aux_peg, to_peg, from_peg);
}

// Перевірка всіх рядків таблиці тестів через assert
void runTests() {
    // Рядки 1–5: коректні значення кількості дисків та рекурсивний підрахунок (включно з базовим n = 1 і глибиною >= 3)
    assert(isValidDiskCount(1) && countHanoiMoves(1) == 1LL);
    assert(isValidDiskCount(2) && countHanoiMoves(2) == 3LL);
    assert(isValidDiskCount(3) && countHanoiMoves(3) == 7LL);
    assert(isValidDiskCount(4) && countHanoiMoves(4) == 15LL);
    assert(isValidDiskCount(10) && countHanoiMoves(10) == 1023LL);

    // Рядки 6–8: некоректні вхідні дані
    assert(!isValidDiskCount(0) && countHanoiMoves(0) == 0LL);
    assert(!isValidDiskCount(-3) && countHanoiMoves(-3) == 0LL);
    assert(!isValidDiskCount(11));

    // Рядок 9: перевірка обміну назв стрижнів через посилання (R2)
    std::string peg_a = "A";
    std::string peg_c = "C";
    swapPegNames(peg_a, peg_c);
    assert(peg_a == "C" && peg_c == "A");

    // Рядок 10: перевірка нумерації ходів зі статичною змінною (R4)
    nextMoveNumber(true);
    assert(nextMoveNumber() == 1);
    assert(nextMoveNumber() == 2);
    assert(nextMoveNumber() == 3);
    nextMoveNumber(true);
}
