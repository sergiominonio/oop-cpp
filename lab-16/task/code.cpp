#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <clocale>

struct ToolingTelemetry {
    std::size_t liveObjects = 0;
    std::size_t totalCreated = 0;
    std::size_t totalDestroyed = 0;
};

class ProductionTooling {
public:
    ProductionTooling(std::string id, ToolingTelemetry& telemetry) noexcept
        : mId(std::move(id)), mTelemetry(telemetry) {
        ++mTelemetry.liveObjects;
        ++mTelemetry.totalCreated;
    }

    ProductionTooling(const ProductionTooling&) = delete;
    ProductionTooling& operator=(const ProductionTooling&) = delete;
    ProductionTooling(ProductionTooling&&) = delete;
    ProductionTooling& operator=(ProductionTooling&&) = delete;

    ~ProductionTooling() noexcept {
        --mTelemetry.liveObjects;
        ++mTelemetry.totalDestroyed;
    }

    [[nodiscard]] const std::string& id() const noexcept {
        return mId;
    }

private:
    std::string mId;
    ToolingTelemetry& mTelemetry;
};

// R1, R3: Незалежний слабкий підписник, який не утримує володіння
class WeakSubscriber {
public:
    explicit WeakSubscriber(const std::shared_ptr<ProductionTooling>& target) noexcept
        : mObserver(target) {
    }

    [[nodiscard]] std::optional<std::string> tryReadId() const noexcept {
        if (std::shared_ptr<ProductionTooling> locked = mObserver.lock()) {
            return locked->id();
        }
        return std::nullopt;
    }

    [[nodiscard]] std::string statusLabel() const {
        if (const std::optional<std::string> value = tryReadId(); value.has_value()) {
            return *value;
        }
        return "expired";
    }

    [[nodiscard]] bool isExpired() const noexcept {
        return mObserver.expired();
    }

private:
    std::weak_ptr<ProductionTooling> mObserver;
};

// R2: Сценарій передачі одного власника через std::unique_ptr
std::unique_ptr<ProductionTooling> createExclusiveTooling(
    std::string id,
    ToolingTelemetry& telemetry) {
    return std::make_unique<ProductionTooling>(std::move(id), telemetry);
}

std::unique_ptr<ProductionTooling> transferExclusiveOwner(
    std::unique_ptr<ProductionTooling> source) noexcept {
    return source;
}

void runAutomatedTests() {
    ToolingTelemetry telemetry;

    // 1. R2: Перевірка передачі одного власника (std::unique_ptr)
    {
        std::unique_ptr<ProductionTooling> stage1 = createExclusiveTooling("O-12", telemetry);
        assert(stage1 != nullptr);
        assert(telemetry.liveObjects == 1);

        const ProductionTooling* expectedPtr = stage1.get();
        std::unique_ptr<ProductionTooling> stage2 = transferExclusiveOwner(std::move(stage1));
        assert(stage1 == nullptr);
        assert(stage2 != nullptr);
        assert(stage2.get() == expectedPtr);
        assert(stage2->id() == "O-12");
        assert(telemetry.liveObjects == 1);
    }
    assert(telemetry.liveObjects == 0);

    // 2. R3: Звичайний порядок (Запуск утримує -> Збирання метрик -> відпустити регістр -> завершити метрики)
    {
        std::vector<long> strongTrace;

        // Початково Запуск утримує запис O-12
        std::shared_ptr<ProductionTooling> launchRegister =
            std::make_shared<ProductionTooling>("O-12", telemetry);
        WeakSubscriber subscriber(launchRegister);

        strongTrace.push_back(launchRegister.use_count()); // 1
        assert(launchRegister.use_count() == 1);
        assert(telemetry.liveObjects == 1);
        assert(subscriber.tryReadId() == std::optional<std::string>("O-12"));

        // Запуск другої задачі (Збирання метрик бере окреме володіння)
        std::shared_ptr<ProductionTooling> metricsCollector = launchRegister;
        strongTrace.push_back(launchRegister.use_count()); // 2
        assert(launchRegister.use_count() == 2);
        assert(telemetry.liveObjects == 1);
        assert(subscriber.tryReadId() == std::optional<std::string>("O-12"));

        // Перший reset: відпустити регістр (Запуск)
        launchRegister.reset();
        strongTrace.push_back(metricsCollector.use_count()); // 1
        assert(metricsCollector.use_count() == 1);
        assert(telemetry.liveObjects == 1);
        assert(subscriber.tryReadId() == std::optional<std::string>("O-12"));

        // Другий reset: завершити другу задачу (Збирання метрик)
        metricsCollector.reset();
        strongTrace.push_back(0); // 0
        assert(telemetry.liveObjects == 0);
        assert(!subscriber.tryReadId().has_value());
        assert(subscriber.isExpired());

        assert((strongTrace == std::vector<long>{ 1, 2, 1, 0 }));
    }

    // 3. R3: Зворотний порядок (Запуск утримує -> Збирання метрик -> завершити метрики -> відпустити регістр)
    {
        std::vector<long> reverseTrace;

        std::shared_ptr<ProductionTooling> launchRegister =
            std::make_shared<ProductionTooling>("O-12", telemetry);
        WeakSubscriber subscriber(launchRegister);
        reverseTrace.push_back(launchRegister.use_count()); // 1

        std::shared_ptr<ProductionTooling> metricsCollector = launchRegister;
        reverseTrace.push_back(launchRegister.use_count()); // 2

        // Перший reset у зворотному порядку: завершується друга задача (Метрики)
        metricsCollector.reset();
        reverseTrace.push_back(launchRegister.use_count()); // 1
        assert(launchRegister.use_count() == 1);
        assert(telemetry.liveObjects == 1);
        assert(subscriber.tryReadId() == std::optional<std::string>("O-12"));

        // Другий reset у зворотному порядку: відпускається регістр (Запуск)
        launchRegister.reset();
        reverseTrace.push_back(0); // 0
        assert(telemetry.liveObjects == 0);
        assert(!subscriber.tryReadId().has_value());
        assert(subscriber.isExpired());

        assert((reverseTrace == std::vector<long>{ 1, 2, 1, 0 }));
    }

    // 4. R4: Обов'язковий експеримент — третя незалежна програма, порядок завершення 2 -> 1 -> 3
    {
        std::vector<long> threeProgramsTrace;

        std::shared_ptr<ProductionTooling> prog1Launch =
            std::make_shared<ProductionTooling>("O-12", telemetry);
        WeakSubscriber subscriber(prog1Launch);
        threeProgramsTrace.push_back(prog1Launch.use_count()); // 1

        std::shared_ptr<ProductionTooling> prog2Metrics = prog1Launch;
        threeProgramsTrace.push_back(prog1Launch.use_count()); // 2

        std::shared_ptr<ProductionTooling> prog3Audit = prog1Launch;
        threeProgramsTrace.push_back(prog1Launch.use_count()); // 3
        assert(telemetry.liveObjects == 1);

        // Завершення 2 (Збирання метрик)
        prog2Metrics.reset();
        threeProgramsTrace.push_back(prog1Launch.use_count()); // 2
        assert(telemetry.liveObjects == 1);
        assert(subscriber.tryReadId() == std::optional<std::string>("O-12"));

        // Завершення 1 (Запуск)
        prog1Launch.reset();
        threeProgramsTrace.push_back(prog3Audit.use_count()); // 1
        assert(telemetry.liveObjects == 1);
        assert(subscriber.tryReadId() == std::optional<std::string>("O-12"));

        // Завершення 3 (Третя незалежна програма)
        prog3Audit.reset();
        threeProgramsTrace.push_back(0); // 0
        assert(telemetry.liveObjects == 0);
        assert(subscriber.isExpired());

        assert((threeProgramsTrace == std::vector<long>{ 1, 2, 3, 2, 1, 0 }));
    }

    assert(telemetry.liveObjects == 0);
    assert(telemetry.totalCreated == telemetry.totalDestroyed);
}

int main() {
    setlocale(LC_ALL, "");
    runAutomatedTests();

    ToolingTelemetry telemetry;
    std::cout << "=== Варіант 12. Оснастка виробництва (ID: O-12) ===\n\n";

    // Сценарій 1: Звичайний порядок (Запуск -> Метрики)
    {
        std::cout << "1. Звичайний порядок завершення (Запуск -> Метрики):\n";
        auto launch = std::make_shared<ProductionTooling>("O-12", telemetry);
        WeakSubscriber subscriber(launch);
        std::cout << "  [T0] Запуск утримує запис: сильних = " << launch.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        auto metrics = launch;
        std::cout << "  [T1] Старт Збирання метрик: сильних = " << launch.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        launch.reset();
        std::cout << "  [T2] Відпущено регістр (Запуск reset): сильних = " << metrics.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        metrics.reset();
        std::cout << "  [T3] Завершено Збирання метрик (reset): сильних = 0"
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n\n";
    }

    // Сценарій 2: Зворотний порядок (Метрики -> Запуск)
    {
        std::cout << "2. Зворотний порядок завершення (Метрики -> Запуск):\n";
        auto launch = std::make_shared<ProductionTooling>("O-12", telemetry);
        WeakSubscriber subscriber(launch);
        auto metrics = launch;
        std::cout << "  [T0] Обидві задачі активні: сильних = " << launch.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        metrics.reset();
        std::cout << "  [T1] Першою завершилась задача Метрик: сильних = " << launch.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        launch.reset();
        std::cout << "  [T2] Другим відпущено регістр (Запуск): сильних = 0"
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n\n";
    }

    // Сценарій 3: Обов'язковий експеримент (3 програми, порядок завершення 2 -> 1 -> 3)
    {
        std::cout << "3. Обов'язковий експеримент (3 програми, порядок завершення 2 -> 1 -> 3):\n";
        auto prog1 = std::make_shared<ProductionTooling>("O-12", telemetry);
        auto prog2 = prog1;
        auto prog3 = prog1;
        WeakSubscriber subscriber(prog1);

        std::cout << "  [T0] Активні 3 програми: сильних = " << prog1.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        prog2.reset();
        std::cout << "  [T1] Завершилась Програма 2 (Метрики): сильних = " << prog1.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        prog1.reset();
        std::cout << "  [T2] Завершилась Програма 1 (Запуск): сильних = " << prog3.use_count()
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n";

        prog3.reset();
        std::cout << "  [T3] Завершилась Програма 3 (Незалежна): сильних = 0"
            << ", живих = " << telemetry.liveObjects
            << ", підписник = " << subscriber.statusLabel() << "\n\n";
    }

    std::cout << "Контроль пам'яті: створено = " << telemetry.totalCreated
        << ", знищено = " << telemetry.totalDestroyed
        << ", живих об'єктів = " << telemetry.liveObjects << "\n";

    return 0;
}
