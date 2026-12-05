#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>
#include <utility>
#include <cassert>
#include <clocale>

// Константи правил варіанта 12
constexpr int MIN_RENTAL_HOURS = 1;
constexpr int MAX_RENTAL_HOURS = 72;

constexpr long long TARIFF_A_RATE_PER_HOUR_KOP = 3000LL;
constexpr long long TARIFF_B_BLOCK_RATE_KOP = 2600LL;
constexpr long long TARIFF_B_SETUP_FEE_KOP = 3000LL;
constexpr int TARIFF_B_BLOCK_HOURS = 2;

// Базовий абстрактний клас оренди телескопа (R1, R2)
class TelescopeRental {
public:
    TelescopeRental(std::string model, int hours)
        : model_(std::move(model)), hours_(hours) {
        if (model_.empty()) {
            throw std::invalid_argument("Назва моделі телескопа не може бути порожньою.");
        }
        if (hours_ < MIN_RENTAL_HOURS || hours_ > MAX_RENTAL_HOURS) {
            throw std::invalid_argument("Тривалість оренди має бути в межах 1–72 годин.");
        }
    }

    virtual ~TelescopeRental() = default;

    const std::string& model() const {
        return model_;
    }

    int hours() const {
        return hours_;
    }

    // R2. Безпечна зміна тривалості: при порушенні меж стан не змінюється
    bool extendHours(int extra_hours) {
        if (extra_hours <= 0 || extra_hours > MAX_RENTAL_HOURS - hours_) {
            return false;
        }
        hours_ += extra_hours;
        return true;
    }

    // Невіртуальний публічний інтерфейс (NVI) для розрахунку вартості в копійках
    long long costKopecks() const {
        return computeTariffKopecks(hours_);
    }

    virtual std::string tariffName() const = 0;

protected:
    virtual long long computeTariffKopecks(int hours) const = 0;

private:
    std::string model_;
    int hours_;
};

// R3 (реалізація 1). Тариф A: 3000 * h коп.
class HourlyRental final : public TelescopeRental {
public:
    HourlyRental(std::string model, int hours)
        : TelescopeRental(std::move(model), hours) {
    }

    std::string tariffName() const override {
        return "Тариф A (погодинний)";
    }

protected:
    long long computeTariffKopecks(int hours) const override {
        return TARIFF_A_RATE_PER_HOUR_KOP * static_cast<long long>(hours);
    }
};

// R3 (реалізація 2). Тариф B: 2600 * ceil(h / 2) + 3000 коп.
class BlockRental final : public TelescopeRental {
public:
    BlockRental(std::string model, int hours)
        : TelescopeRental(std::move(model), hours) {
    }

    std::string tariffName() const override {
        return "Тариф B (пакетний 2 год)";
    }

protected:
    long long computeTariffKopecks(int hours) const override {
        long long blocks = (static_cast<long long>(hours) + TARIFF_B_BLOCK_HOURS - 1) / TARIFF_B_BLOCK_HOURS;
        return TARIFF_B_BLOCK_RATE_KOP * blocks + TARIFF_B_SETUP_FEE_KOP;
    }
};

// Клас рахунку оренди: одноосібна власність через unique_ptr та поліморфізм без розгалужень (R1, R3)
class RentalInvoice {
public:
    RentalInvoice() = default;

    void addItem(std::unique_ptr<TelescopeRental> item) {
        if (!item) {
            throw std::invalid_argument("Неможливо додати порожній вказівник позиції до рахунку.");
        }
        items_.push_back(std::move(item));
    }

    std::size_t itemCount() const {
        return items_.size();
    }

    const TelescopeRental& itemAt(std::size_t index) const {
        return *items_.at(index);
    }

    TelescopeRental& itemAt(std::size_t index) {
        return *items_.at(index);
    }

    long long totalKopecks() const {
        long long sum = 0LL;
        for (const auto& item : items_) {
            sum += item->costKopecks();
        }
        return sum;
    }

private:
    std::vector<std::unique_ptr<TelescopeRental>> items_;
};

// Прототипи вільних функцій звіту та тестування
void printInvoice(const RentalInvoice& invoice);
void runTests();

int main() {
    setlocale(LC_ALL, "");

    // 1. Запуск усіх модульних та граничних тестів
    runTests();
    std::cout << "Усі модульні тести (assert) успішно пройдено.\n\n";

    // 2. Сценарій 1: контрольний рахунок A(1 год) + B(5 год) та експеримент 4 і 5 год
    std::cout << "=== Сценарій 1: Контрольний рахунок оренди телескопів ===\n";
    RentalInvoice invoice;
    invoice.addItem(std::make_unique<HourlyRental>("Sky-Watcher 200P", 1));
    invoice.addItem(std::make_unique<BlockRental>("Celestron NexStar 8SE", 5));
    printInvoice(invoice);

    // 3. Сценарій 2: відхилення некоректного продовження та перехоплення винятку конструктора
    std::cout << "\n=== Сценарій 2: Некоректні дані та збереження стану ===\n";
    bool extended = invoice.itemAt(1).extendHours(68); // 5 + 68 = 73 > 72 -> має бути відхилено
    std::cout << "Спроба продовжити позицію B(5 год) на +68 год: "
        << (extended ? "дозволено" : "відхилено")
        << " | Поточна тривалість: " << invoice.itemAt(1).hours()
        << " год | Підсумок рахунку: " << invoice.totalKopecks() << " коп.\n";

    try {
        HourlyRental invalid_rental("Meade LX90", 73);
        (void)invalid_rental;
    }
    catch (const std::invalid_argument& ex) {
        std::cout << "[Перехоплено виняток R1] " << ex.what() << "\n";
    }

    return 0;
}

void printInvoice(const RentalInvoice& invoice) {
    if (invoice.itemCount() == 0) {
        std::cout << "Рахунок порожній. Підсумок: 0 коп.\n";
        return;
    }
    for (std::size_t i = 0; i < invoice.itemCount(); ++i) {
        const TelescopeRental& item = invoice.itemAt(i);
        std::cout << (i + 1) << ". " << item.model()
            << " | " << item.tariffName()
            << " | " << item.hours() << " год"
            << " | Вартість: " << item.costKopecks() << " коп.\n";
    }
    std::cout << "Підсумок рахунку: " << invoice.totalKopecks() << " коп.\n";
}

void runTests() {
    auto expectInvalid = [](bool is_block, const std::string& model, int hours) {
        bool thrown = false;
        try {
            if (is_block) {
                BlockRental b(model, hours);
                (void)b;
            }
            else {
                HourlyRental h(model, hours);
                (void)h;
            }
        }
        catch (const std::invalid_argument&) {
            thrown = true;
        }
        assert(thrown);
        };

    // Тест 1 (R1, R4): межі 0 / 1 / 72 / 73 годин та порожня назва
    expectInvalid(false, "Telescope", 0);
    expectInvalid(false, "Telescope", 73);
    expectInvalid(true, "Telescope", 0);
    expectInvalid(true, "Telescope", 73);
    expectInvalid(false, "", 5);

    HourlyRental a_min("Telescope A", 1);
    HourlyRental a_max("Telescope A", 72);
    BlockRental b_min("Telescope B", 1);
    BlockRental b_max("Telescope B", 72);
    assert(a_min.hours() == 1 && a_min.costKopecks() == 3000LL);
    assert(a_max.hours() == 72 && a_max.costKopecks() == 216000LL);
    assert(b_min.hours() == 1 && b_min.costKopecks() == 5600LL);
    assert(b_max.hours() == 72 && b_max.costKopecks() == 96600LL);

    // Тест 2 (R4, R5): порожній рахунок
    RentalInvoice empty_invoice;
    assert(empty_invoice.itemCount() == 0);
    assert(empty_invoice.totalKopecks() == 0LL);

    // Тест 3 (R3, R4, R5): контрольний змішаний рахунок A(1) + B(5) = 13800 коп.
    RentalInvoice invoice;
    invoice.addItem(std::make_unique<HourlyRental>("Model A", 1));
    invoice.addItem(std::make_unique<BlockRental>("Model B", 5));
    assert(invoice.itemCount() == 2);
    assert(invoice.itemAt(0).costKopecks() == 3000LL);
    assert(invoice.itemAt(1).costKopecks() == 10800LL);
    assert(invoice.totalKopecks() == 13800LL);

    // Тест 4 (R2, R4): відхилення продовження оренди не змінює тривалість, тариф і ціну
    assert(!invoice.itemAt(1).extendHours(68)); // 5 + 68 = 73 > 72
    assert(!invoice.itemAt(1).extendHours(0));
    assert(!invoice.itemAt(1).extendHours(-3));
    assert(invoice.itemAt(1).hours() == 5);
    assert(invoice.itemAt(1).tariffName() == "Тариф B (пакетний 2 год)");
    assert(invoice.itemAt(1).costKopecks() == 10800LL);
    assert(invoice.totalKopecks() == 13800LL);

    // Тест 5 (R1, R2): коректне продовження оренди до межі 72 год
    assert(invoice.itemAt(0).extendHours(71)); // 1 + 71 = 72
    assert(invoice.itemAt(0).hours() == 72);
    assert(invoice.itemAt(0).costKopecks() == 216000LL);
    assert(invoice.totalKopecks() == 226800LL);

    // Тест 6 і 7 (R4, R5): граничні випадки формули B та експеримент 4 і 5 годин
    BlockRental b1("B1", 1);
    BlockRental b2("B2", 2);
    assert(b1.costKopecks() == 5600LL && b2.costKopecks() == 5600LL); // 1 і 2 год -> 1 блок

    BlockRental b3("B3", 3);
    BlockRental b4("B4", 4);
    BlockRental b5("B5", 5);
    assert(b3.costKopecks() == 8200LL);
    assert(b4.costKopecks() == 8200LL);
    assert(b5.costKopecks() == 10800LL);
    assert(b5.costKopecks() - b4.costKopecks() == 2600LL); // Різниця 4 та 5 год для B

    HourlyRental a4("A4", 4);
    HourlyRental a5("A5", 5);
    assert(a4.costKopecks() == 12000LL);
    assert(a5.costKopecks() == 15000LL);
    assert(a5.costKopecks() - a4.costKopecks() == 3000LL); // Різниця 4 та 5 год для A

    // Тест 8 (R1): захист від додавання порожнього unique_ptr
    bool null_thrown = false;
    try {
        invoice.addItem(nullptr);
    }
    catch (const std::invalid_argument&) {
        null_thrown = true;
    }
    assert(null_thrown);
    assert(invoice.itemCount() == 2);
}
