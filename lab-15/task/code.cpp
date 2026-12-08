#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>
#include <clocale>

enum class FactoryStatus {
    Ok,
    EarlyInvalidId,
    EarlyProductionLimitExceeded,
    LateOutfittingError
};

constexpr std::string_view toString(FactoryStatus status) noexcept {
    switch (status) {
    case FactoryStatus::Ok:
        return "Ok (Успішно створено)";
    case FactoryStatus::EarlyInvalidId:
        return "EarlyInvalidId (Рання відмова: некоректний ID)";
    case FactoryStatus::EarlyProductionLimitExceeded:
        return "EarlyProductionLimitExceeded (Рання відмова: перевищено ліміт виробництва)";
    case FactoryStatus::LateOutfittingError:
        return "LateOutfittingError (Пізня відмова: помилка оснащення після виділення)";
    }
    return "Unknown";
}

struct LifecycleTelemetry {
    std::size_t liveCount = 0;
    std::size_t totalAllocations = 0;
    std::size_t totalConstructed = 0;
    std::size_t totalDestroyed = 0;
};

class ClassOutfitting {
public:
    ClassOutfitting(int id, int equipmentUnits, LifecycleTelemetry& telemetry) noexcept
        : mId(id), mUnits(equipmentUnits), mTelemetry(telemetry) {
        ++mTelemetry.liveCount;
        ++mTelemetry.totalConstructed;
    }

    ClassOutfitting(const ClassOutfitting&) = delete;
    ClassOutfitting& operator=(const ClassOutfitting&) = delete;
    ClassOutfitting(ClassOutfitting&&) = delete;
    ClassOutfitting& operator=(ClassOutfitting&&) = delete;

    ~ClassOutfitting() noexcept {
        --mTelemetry.liveCount;
        ++mTelemetry.totalDestroyed;
    }

    [[nodiscard]] int id() const noexcept { return mId; }
    [[nodiscard]] int equipmentUnits() const noexcept { return mUnits; }
    [[nodiscard]] bool isOutfitted() const noexcept { return mOutfitted; }

    void markOutfitted() noexcept { mOutfitted = true; }

private:
    int mId;
    int mUnits;
    bool mOutfitted = false;
    LifecycleTelemetry& mTelemetry;
};

class ClassOutfittingFactory {
public:
    ClassOutfittingFactory(int maxProductionLimit, LifecycleTelemetry& telemetry) noexcept
        : mMaxProductionLimit(maxProductionLimit), mTelemetry(telemetry) {
    }

    // R1, R2: Повертає std::unique_ptr; рання відмова до виділення, пізня — з відкатом у фабриці
    [[nodiscard]] std::unique_ptr<ClassOutfitting> create(
        int id,
        int equipmentUnits = 10,
        bool simulateLateFailure = false,
        FactoryStatus* outStatus = nullptr) {
        // Фаза 1: Рання перевірка до виділення пам'яті
        if (id <= 0) {
            setStatus(outStatus, FactoryStatus::EarlyInvalidId);
            return nullptr;
        }
        if (equipmentUnits <= 0 || equipmentUnits > mMaxProductionLimit) {
            setStatus(outStatus, FactoryStatus::EarlyProductionLimitExceeded);
            return nullptr;
        }

        // Фаза 2: Виділення пам'яті та конструювання під тимчасовим володінням фабрики
        ++mTelemetry.totalAllocations;
        std::unique_ptr<ClassOutfitting> draft =
            std::make_unique<ClassOutfitting>(id, equipmentUnits, mTelemetry);

        // Пізня перевірка оснащення (після виділення пам'яті)
        if (simulateLateFailure) {
            setStatus(outStatus, FactoryStatus::LateOutfittingError);
            // При виході з області видимості draft автоматично знищує об'єкт (liveCount: 1 -> 0)
            return nullptr;
        }

        draft->markOutfitted();
        setStatus(outStatus, FactoryStatus::Ok);

        // Фаза 3: Передача ексклюзивного володіння клієнту
        return draft;
    }

    [[nodiscard]] int maxProductionLimit() const noexcept {
        return mMaxProductionLimit;
    }

private:
    static void setStatus(FactoryStatus* outStatus, FactoryStatus value) noexcept {
        if (outStatus != nullptr) {
            *outStatus = value;
        }
    }

    int mMaxProductionLimit;
    LifecycleTelemetry& mTelemetry;
};

void runAutomatedTests() {
    LifecycleTelemetry telemetry;
    ClassOutfittingFactory factory(100, telemetry);

    // 1. Окрема рання відмова: ID 0 (відхиляється до виділення пам'яті)
    {
        FactoryStatus status = FactoryStatus::Ok;
        auto invalidObj = factory.create(0, 10, false, &status);
        assert(invalidObj == nullptr);
        assert(status == FactoryStatus::EarlyInvalidId);
        assert(telemetry.totalAllocations == 0);
        assert(telemetry.liveCount == 0);
    }

    // 2. Окрема пізня відмова для ID 64 (виділення відбулося, але об'єкт знищено у фабриці)
    {
        const std::size_t allocBefore = telemetry.totalAllocations;
        const std::size_t destroyedBefore = telemetry.totalDestroyed;
        FactoryStatus status = FactoryStatus::Ok;

        auto lateFailedObj = factory.create(64, 20, true, &status);
        assert(lateFailedObj == nullptr);
        assert(status == FactoryStatus::LateOutfittingError);
        assert(telemetry.totalAllocations == allocBefore + 1);
        assert(telemetry.totalDestroyed == destroyedBefore + 1);
        assert(telemetry.liveCount == 0);
    }

    // 3. Обов'язковий експеримент: вхідний ліміт виробництва (150 > 100 -> відмова до виділення)
    {
        const std::size_t allocBefore = telemetry.totalAllocations;
        FactoryStatus status = FactoryStatus::Ok;

        auto overLimitObj = factory.create(70, 150, false, &status);
        assert(overLimitObj == nullptr);
        assert(status == FactoryStatus::EarlyProductionLimitExceeded);
        assert(telemetry.totalAllocations == allocBefore);
        assert(telemetry.liveCount == 0);
    }

    // 4. Окремий межовий тест: межа 100 (успіх), 101 (відмова до виділення), ID 1 (успіх)
    {
        const std::size_t allocBefore = telemetry.totalAllocations;
        FactoryStatus statusOver = FactoryStatus::Ok;
        auto edgeOver = factory.create(71, 101, false, &statusOver);
        assert(edgeOver == nullptr);
        assert(statusOver == FactoryStatus::EarlyProductionLimitExceeded);
        assert(telemetry.totalAllocations == allocBefore);

        FactoryStatus statusExact = FactoryStatus::EarlyInvalidId;
        auto edgeExact = factory.create(72, 100, false, &statusExact);
        assert(edgeExact != nullptr);
        assert(statusExact == FactoryStatus::Ok);
        assert(telemetry.liveCount == 1);

        FactoryStatus statusMinId = FactoryStatus::EarlyInvalidId;
        auto edgeMinId = factory.create(1, 1, false, &statusMinId);
        assert(edgeMinId != nullptr);
        assert(statusMinId == FactoryStatus::Ok);
        assert(telemetry.liveCount == 2);
    }
    assert(telemetry.liveCount == 0);

    // 5. Позитивна траса 2 -> 1 -> 0 для записів 50 і 64 + перевірка std::move
    const std::size_t constructedBefore = telemetry.totalConstructed;
    const std::size_t destroyedBefore = telemetry.totalDestroyed;
    std::vector<std::size_t> destructionTrace;

    {
        FactoryStatus status50 = FactoryStatus::EarlyInvalidId;
        auto source50 = factory.create(50, 40, false, &status50);
        assert(source50 != nullptr);
        assert(status50 == FactoryStatus::Ok);
        assert(telemetry.liveCount == 1);

        // R2: Перевірка успішної передачі, порожнього джерела і адреси живої цілі
        const ClassOutfitting* expectedAddr = source50.get();
        std::unique_ptr<ClassOutfitting> target50 = std::move(source50);
        assert(source50 == nullptr);
        assert(target50 != nullptr);
        assert(target50.get() == expectedAddr);
        assert(target50->id() == 50);

        FactoryStatus status64 = FactoryStatus::EarlyInvalidId;
        auto target64 = factory.create(64, 60, false, &status64);
        assert(target64 != nullptr);
        assert(status64 == FactoryStatus::Ok);
        assert(telemetry.liveCount == 2);

        // Фіксуємо трасу знищення: 2 -> 1 -> 0
        destructionTrace.push_back(telemetry.liveCount); // 2
        target64.reset();
        destructionTrace.push_back(telemetry.liveCount); // 1
        target50.reset();
        destructionTrace.push_back(telemetry.liveCount); // 0
    }

    assert((destructionTrace == std::vector<std::size_t>{ 2, 1, 0 }));
    assert(telemetry.liveCount == 0);
    const std::size_t createdInPositiveScope = telemetry.totalConstructed - constructedBefore;
    const std::size_t destroyedInPositiveScope = telemetry.totalDestroyed - destroyedBefore;
    assert(createdInPositiveScope == 2);
    assert(destroyedInPositiveScope == createdInPositiveScope);

    // 6. R3: Відновлення після повторного запуску
    {
        auto again50 = factory.create(50, 30);
        auto again64 = factory.create(64, 30);
        assert(again50 != nullptr && again64 != nullptr);
        assert(telemetry.liveCount == 2);
    }
    assert(telemetry.liveCount == 0);
    assert(telemetry.totalConstructed == telemetry.totalDestroyed);
}

int main() {
    setlocale(LC_ALL, "");
    runAutomatedTests();

    LifecycleTelemetry telemetry;
    ClassOutfittingFactory factory(100, telemetry);

    std::cout << "=== Демонстрація Варіанту 12 (Оснащення класів) ===\n";

    // Рання відмова: ID 0
    FactoryStatus status = FactoryStatus::Ok;
    auto badId = factory.create(0, 10, false, &status);
    std::cout << "1. Запит ID 0 -> " << toString(status)
        << " | Живих об'єктів: " << telemetry.liveCount << "\n";

    // Пізня відмова: ID 64
    auto lateFail = factory.create(64, 25, true, &status);
    std::cout << "2. Запит ID 64 (пізня помилка) -> " << toString(status)
        << " | Живих об'єктів: " << telemetry.liveCount << "\n";

    // Обов'язковий експеримент: перевищення ліміту виробництва (150 > 100)
    auto overLimit = factory.create(70, 150, false, &status);
    std::cout << "3. Запит ID 70 (150 од. при ліміті 100) -> " << toString(status)
        << " | Живих об'єктів: " << telemetry.liveCount << "\n";

    // Позитивний сценарій: записи 50 і 64
    {
        auto raw50 = factory.create(50, 40, false, &status);
        const void* addrBeforeMove = raw50.get();
        auto item50 = std::move(raw50);

        std::cout << "4. Створено ID 50 та перенесено: джерело порожнє = "
            << (raw50 == nullptr ? "так" : "ні")
            << ", адреса збережена = "
            << (item50.get() == addrBeforeMove ? "так" : "ні")
            << " | Живих об'єктів: " << telemetry.liveCount << "\n";

        auto item64 = factory.create(64, 60, false, &status);
        std::cout << "5. Створено ID 64 | Живих об'єктів: " << telemetry.liveCount << "\n";

        std::cout << "6. Траса звільнення зі scope: " << telemetry.liveCount;
        item64.reset();
        std::cout << " -> " << telemetry.liveCount;
        item50.reset();
        std::cout << " -> " << telemetry.liveCount << "\n";
    }

    std::cout << "Підсумок: успішно створено у позитивному блоці = 2, "
        << "усього сконструйовано = " << telemetry.totalConstructed
        << ", усього деструкторів = " << telemetry.totalDestroyed << "\n";

    return 0;
}
