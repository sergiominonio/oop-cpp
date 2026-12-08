#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <clocale>

// R2. Коди результатів операцій через enum class
enum class OperationStatus {
    Ok,
    NonPositiveAmount,
    InsufficientStock,
    CapacityExceeded,
    NotMultipleOfThree
};

constexpr std::string_view toString(OperationStatus status) noexcept {
    switch (status) {
    case OperationStatus::Ok:                 return "Ok (Успішно)";
    case OperationStatus::NonPositiveAmount:  return "NonPositiveAmount (Кількість має бути > 0)";
    case OperationStatus::InsufficientStock:  return "InsufficientStock (Недостатньо матеріалу)";
    case OperationStatus::CapacityExceeded:   return "CapacityExceeded (Перевищено місткість)";
    case OperationStatus::NotMultipleOfThree: return "NotMultipleOfThree (Поповнення не кратне 3)";
    }
    return "Unknown";
}

// R1, R2. Клас ресурсного осередку для матеріалів друку
class PrintMaterialCell {
public:
    PrintMaterialCell(std::string code, int initialQuantity, int capacity = 100)
        : code_(std::move(code)),
        quantity_(initialQuantity),
        capacity_(capacity),
        multipleOfThreeOnly_(false) {
        if (code_.empty()) {
            throw std::invalid_argument("Код осередку не може бути порожнім.");
        }
        if (capacity_ <= 0) {
            throw std::invalid_argument("Місткість осередку має бути додатною.");
        }
        if (quantity_ < 0 || quantity_ > capacity_) {
            throw std::invalid_argument("Початковий запас має бути в межах [0, capacity].");
        }
    }

    // R2. Запити стану оголошено const
    [[nodiscard]] const std::string& code() const noexcept {
        return code_;
    }

    [[nodiscard]] int quantity() const noexcept {
        return quantity_;
    }

    [[nodiscard]] int capacity() const noexcept {
        return capacity_;
    }

    [[nodiscard]] int freeSpace() const noexcept {
        return capacity_ - quantity_;
    }

    [[nodiscard]] bool isMultipleOfThreeRequired() const noexcept {
        return multipleOfThreeOnly_;
    }

    [[nodiscard]] std::string_view stateName() const noexcept {
        if (quantity_ == 0) {
            return "Порожній";
        }
        if (quantity_ == capacity_) {
            return "Заповнений";
        }
        return "Робочий";
    }

    // R4. Увімкнення/вимкнення вимоги кратності поповнення трьом
    void setMultipleOfThreeRule(bool enabled) noexcept {
        multipleOfThreeOnly_ = enabled;
    }

    // R2. Видача матеріалу: зміна стану лише після всіх перевірок
    [[nodiscard]] OperationStatus issue(int amount) noexcept {
        if (amount <= 0) {
            return OperationStatus::NonPositiveAmount;
        }
        if (amount > quantity_) {
            return OperationStatus::InsufficientStock;
        }
        quantity_ -= amount;
        return OperationStatus::Ok;
    }

    // R2, R4. Поповнення матеріалу: перевірка додатності, вимоги варіанта та місткості
    [[nodiscard]] OperationStatus replenish(int amount) noexcept {
        if (amount <= 0) {
            return OperationStatus::NonPositiveAmount;
        }
        if (multipleOfThreeOnly_ && (amount % 3 != 0)) {
            return OperationStatus::NotMultipleOfThree;
        }
        if (amount > freeSpace()) {
            return OperationStatus::CapacityExceeded;
        }
        quantity_ += amount;
        return OperationStatus::Ok;
    }

private:
    std::string code_;
    int quantity_;
    int capacity_;
    bool multipleOfThreeOnly_;
};

// Прототипи сценаріїв тестування
void runBaselineAndBoundaryTests();
void runControlTraceAndExperiment();

int main() {
    setlocale(LC_ALL, "");

    // 1. Підтвердження базових та межових тестів (R1, R2, R3)
    runBaselineAndBoundaryTests();
    std::cout << "[OK] Базові та межові тести (0 / 1 / capacity) успішно пройдено.\n\n";

    // 2. Контрольна траса та зміна вимоги варіанта (R3, R4, R5)
    runControlTraceAndExperiment();

    return 0;
}

void runBaselineAndBoundaryTests() {
    auto expectInvalidArgs = [](const std::string& code, int initial, int capacity) {
        bool thrown = false;
        try {
            PrintMaterialCell cell(code, initial, capacity);
            (void)cell;
        }
        catch (const std::invalid_argument&) {
            thrown = true;
        }
        assert(thrown);
        };

    // R1. Перевірка конструктора
    expectInvalidArgs("", 10, 100);       // порожній код
    expectInvalidArgs("ERR-1", 10, 0);    // нульова місткість
    expectInvalidArgs("ERR-2", 10, -5);   // від'ємна місткість
    expectInvalidArgs("ERR-3", -1, 100);  // запас < 0
    expectInvalidArgs("ERR-4", 101, 100); // запас > capacity

    // R2. Перевірка const-інтерфейсу
    const PrintMaterialCell constCell("CONST-1", 25, 100);
    assert(constCell.code() == "CONST-1");
    assert(constCell.quantity() == 25);
    assert(constCell.capacity() == 100);
    assert(constCell.freeSpace() == 75);
    assert(!constCell.isMultipleOfThreeRequired());
    assert(constCell.stateName() == "Робочий");

    // R3. Межові тести для 0 / 1 та capacity (100)
    PrintMaterialCell minCap("MIN-CAP", 0, 1);
    assert(minCap.stateName() == "Порожній");
    assert(minCap.issue(0) == OperationStatus::NonPositiveAmount);
    assert(minCap.replenish(0) == OperationStatus::NonPositiveAmount);
    assert(minCap.issue(1) == OperationStatus::InsufficientStock);
    assert(minCap.replenish(1) == OperationStatus::Ok);
    assert(minCap.quantity() == 1 && minCap.stateName() == "Заповнений");
    assert(minCap.replenish(1) == OperationStatus::CapacityExceeded);
    assert(minCap.issue(1) == OperationStatus::Ok);
    assert(minCap.quantity() == 0 && minCap.stateName() == "Порожній");

    PrintMaterialCell fullCap("FULL-CAP", 100, 100);
    assert(fullCap.stateName() == "Заповнений");
    assert(fullCap.replenish(1) == OperationStatus::CapacityExceeded);
    assert(fullCap.issue(100) == OperationStatus::Ok);
    assert(fullCap.quantity() == 0 && fullCap.stateName() == "Порожній");
    assert(fullCap.replenish(101) == OperationStatus::CapacityExceeded);
    assert(fullCap.replenish(100) == OperationStatus::Ok);
    assert(fullCap.quantity() == 100 && fullCap.stateName() == "Заповнений");

    // R3. Контрольна траса у звичайному режимі: A(17), B(5), capacity = 100
    PrintMaterialCell cellA("MAT-A", 17, 100);
    PrintMaterialCell cellB("MAT-B", 5, 100);

    assert(cellA.issue(14) == OperationStatus::Ok);
    assert(cellA.quantity() == 3);
    assert(cellB.quantity() == 5);

    assert(cellA.issue(5) == OperationStatus::InsufficientStock);
    assert(cellA.quantity() == 3);
    assert(cellB.quantity() == 5);
}

void runControlTraceAndExperiment() {
    PrintMaterialCell cellA("MAT-A", 17, 100);
    PrintMaterialCell cellB("MAT-B", 5, 100);

    std::cout << "=== Етап 1. Контрольна траса (звичайний режим) ===\n";
    std::cout << "Старт: A = " << cellA.quantity() << "/" << cellA.capacity()
        << ", B = " << cellB.quantity() << "/" << cellB.capacity() << "\n";

    OperationStatus st1 = cellA.issue(14);
    std::cout << "1) A.issue(14) -> " << toString(st1)
        << " | A/B = " << cellA.quantity() << "/" << cellB.quantity() << "\n";

    OperationStatus st2 = cellA.issue(5);
    std::cout << "2) A.issue(5)  -> " << toString(st2)
        << " | A/B = " << cellA.quantity() << "/" << cellB.quantity() << "\n";

    assert(cellA.quantity() == 3 && cellB.quantity() == 5);

    // R4. Окрема зміна вимоги варіанта після підтвердження базових тестів
    std::cout << "\n=== Етап 2. Обов'язковий експеримент (поповнення A кратне 3) ===\n";
    cellA.setMultipleOfThreeRule(true);
    std::cout << "Увімкнено правило кратності 3 для " << cellA.code()
        << " (вільне місце: " << cellA.freeSpace() << " од.)\n";

    OperationStatus exp1 = cellA.replenish(9);
    std::cout << "3) A.replenish(9)  -> " << toString(exp1)
        << " | A/B = " << cellA.quantity() << "/" << cellB.quantity() << "\n";
    assert(exp1 == OperationStatus::Ok && cellA.quantity() == 12);

    OperationStatus exp2 = cellA.replenish(10);
    std::cout << "4) A.replenish(10) -> " << toString(exp2)
        << " | A/B = " << cellA.quantity() << "/" << cellB.quantity() << "\n";
    assert(exp2 == OperationStatus::NotMultipleOfThree && cellA.quantity() == 12);

    // R5. Підтвердження незалежності другого екземпляра
    assert(cellB.quantity() == 5 && !cellB.isMultipleOfThreeRequired());
    std::cout << "\nПідсумок незалежності екземплярів: "
        << cellA.code() << " = " << cellA.quantity() << " (" << cellA.stateName() << "), "
        << cellB.code() << " = " << cellB.quantity() << " (" << cellB.stateName() << ").\n";
}
