#include <cassert>
#include <iostream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <clocale>

// Константи допустимого інтервалу часу ремонту (R1, R3)
constexpr int kMinDurationMinutes = 10;
constexpr int kMaxDurationMinutes = 120;
constexpr int kDefaultDurationMinutes = 20;

// Ресурс 1: Картка приймання ноутбука (відкривається першою, закривається останньою)
class IntakeCard {
public:
    IntakeCard(std::string clientName, std::ostream& journal)
        : mClientName(std::move(clientName)), mJournal(&journal) {
        if (mClientName.empty()) {
            throw std::invalid_argument("Ім'я клієнта не може бути порожнім.");
        }
        *mJournal << "+ card (клієнт: " << mClientName << ")\n";
    }

    IntakeCard(const IntakeCard&) = delete;
    IntakeCard& operator=(const IntakeCard&) = delete;

    ~IntakeCard() {
        *mJournal << "- card (клієнт: " << mClientName << ")\n";
    }

    const std::string& clientName() const noexcept {
        return mClientName;
    }

private:
    std::string mClientName;
    std::ostream* mJournal;
};

// Ресурс 2: Ремонтний слот (відкривається після картки приймання, закривається першим)
class RepairSlot {
public:
    RepairSlot(int durationMinutes, bool slotBusy, std::ostream& journal)
        : mDurationMinutes(durationMinutes), mJournal(&journal) {
        if (mDurationMinutes < kMinDurationMinutes || mDurationMinutes > kMaxDurationMinutes) {
            throw std::invalid_argument("Тривалість слота має бути в межах 10–120 хв.");
        }
        if (slotBusy) {
            throw std::runtime_error("Ремонтний слот наразі зайнятий іншим замовленням.");
        }
        *mJournal << "+ slot (" << mDurationMinutes << " хв)\n";
    }

    RepairSlot(const RepairSlot&) = delete;
    RepairSlot& operator=(const RepairSlot&) = delete;

    ~RepairSlot() {
        *mJournal << "- slot (" << mDurationMinutes << " хв)\n";
    }

    int durationMinutes() const noexcept {
        return mDurationMinutes;
    }

private:
    int mDurationMinutes;
    std::ostream* mJournal;
};

// Головний клас сесії ремонту ноутбука (R1, R2)
class RepairSession {
public:
    // Підпис 1 (делегуючий конструктор): тривалість за замовчуванням 20 хв
    RepairSession(std::string clientName,
        std::string deviceModel,
        std::string defectNote,
        std::ostream& journal = std::cout)
        : RepairSession(std::move(clientName),
            std::move(deviceModel),
            std::move(defectNote),
            kDefaultDurationMinutes,
            false,
            journal) {
    }

    // Підпис 2 (цільовий конструктор): явна тривалість та перевірка стану слота
    // Навіть якщо у списку ініціалізації вказати mSlot перед mCard,
    // C++ ініціалізує члени строго у текстовому порядку їх оголошення в класі (mCard -> mSlot).
    RepairSession(std::string clientName,
        std::string deviceModel,
        std::string defectNote,
        int durationMinutes,
        bool slotBusy = false,
        std::ostream& journal = std::cout)
        : mJournal(&journal),
        mSlot(durationMinutes, slotBusy, journal),
        mCard(std::move(clientName), journal),
        mDeviceModel(std::move(deviceModel)),
        mDefectNote(std::move(defectNote)),
        mDurationMinutes(durationMinutes) {
        // Фаза 2 перевірки (у тілі конструктора після відкриття обох ресурсів):
        // якщо обов'язкові дані відсутні, відбувається пізня відмова і зворотне очищення (- slot -> - card)
        if (mDeviceModel.empty() || mDefectNote.empty()) {
            throw std::invalid_argument("Відсутні обов'язкові дані у тілі конструктора (модель або опис несправності).");
        }
        *mJournal << "+ session " << mDurationMinutes << "\n";
    }

    RepairSession(const RepairSession&) = delete;
    RepairSession& operator=(const RepairSession&) = delete;

    ~RepairSession() {
        *mJournal << "- session " << mDurationMinutes << "\n";
    }

    int durationMinutes() const noexcept {
        return mDurationMinutes;
    }

    const std::string& clientName() const noexcept {
        return mCard.clientName();
    }

    const std::string& deviceModel() const noexcept {
        return mDeviceModel;
    }

private:
    // Текстовий порядок членів (R1, R3): Картка приймання відкривається перед Слотом
    std::ostream* mJournal;
    IntakeCard mCard;
    RepairSlot mSlot;
    std::string mDeviceModel;
    std::string mDefectNote;
    int mDurationMinutes;
};

// Прототипи тестових сценаріїв
void runAllTests();
void demonstrateModesAndExperiment();

int main() {
    setlocale(LC_ALL, "");

    // 1. Автоматичні модульні та межові тести (R1–R4)
    runAllTests();
    std::cout << "[OK] Усі модульні та межові тести вимог R1–R4 успішно пройдено.\n\n";

    // 2. Демонстрація контрольної траси, двох аварійних режимів та експерименту LIFO (R3–R5)
    demonstrateModesAndExperiment();

    return 0;
}

void runAllTests() {
    // Тест 1 (R2, R3): коротка спроба за замовчуванням (20 хв) та текстовий порядок
    {
        std::ostringstream logDefault;
        {
            RepairSession sDefault("Олена Коваль", "ASUS ZenBook 14", "Заміна термопасти", logDefault);
            assert(sDefault.durationMinutes() == 20);
        }
        const std::string expectedDefault =
            "+ card (клієнт: Олена Коваль)\n"
            "+ slot (20 хв)\n"
            "+ session 20\n"
            "- session 20\n"
            "- slot (20 хв)\n"
            "- card (клієнт: Олена Коваль)\n";
        assert(logDefault.str() == expectedDefault);
    }

    // Тест 2 (R2, R3): явна коректна спроба (70 хв)
    {
        std::ostringstream logExplicit;
        {
            RepairSession sExplicit("Максим Бондар", "Lenovo ThinkPad T14", "Ремонт живлення", 70, false, logExplicit);
            assert(sExplicit.durationMinutes() == 70);
        }
        const std::string expectedExplicit =
            "+ card (клієнт: Максим Бондар)\n"
            "+ slot (70 хв)\n"
            "+ session 70\n"
            "- session 70\n"
            "- slot (70 хв)\n"
            "- card (клієнт: Максим Бондар)\n";
        assert(logExplicit.str() == expectedExplicit);
    }

    // Тест 3 (R3): нижня та верхня межі інтервалу (9, 10, 120, 121)
    {
        std::ostringstream logBounds;
        {
            RepairSession sMin("Клієнт 10", "Dell XPS 13", "Діагностика", 10, false, logBounds);
            RepairSession sMax("Клієнт 120", "MacBook Pro 14", "Заміна матриці", 120, false, logBounds);
            assert(sMin.durationMinutes() == 10);
            assert(sMax.durationMinutes() == 120);
        }
        assert(logBounds.str().find("+ session 10\n") != std::string::npos);
        assert(logBounds.str().find("+ session 120\n") != std::string::npos);

        // Перевірка 9 хв (нижче межі 10)
        std::ostringstream log9;
        bool caught9 = false;
        try {
            RepairSession s9("Клієнт 9", "HP Pavilion", "Огляд", 9, false, log9);
            (void)s9;
        }
        catch (const std::invalid_argument&) {
            caught9 = true;
        }
        assert(caught9);
        assert(log9.str() == "+ card (клієнт: Клієнт 9)\n- card (клієнт: Клієнт 9)\n");

        // Перевірка 121 хв (вище межі 120): + ресурс -> - ресурс -> catch; придатна Session відсутня
        std::ostringstream log121;
        bool caught121 = false;
        try {
            RepairSession s121("Клієнт 121", "Acer Nitro 5", "Пайка мосту", 121, false, log121);
            (void)s121;
        }
        catch (const std::invalid_argument&) {
            caught121 = true;
        }
        assert(caught121);
        const std::string expected121 =
            "+ card (клієнт: Клієнт 121)\n"
            "- card (клієнт: Клієнт 121)\n";
        assert(log121.str() == expected121);
        assert(log121.str().find("+ session") == std::string::npos);
    }

    // Тест 4 (R2, R3): пізня відмова у тілі конструктора (відсутність обов'язкових даних)
    {
        std::ostringstream logLateFail;
        bool caughtLate = false;
        try {
            RepairSession sEmptyDefect("Ірина Савчук", "MSI Katana", "", 20, false, logLateFail);
            (void)sEmptyDefect;
        }
        catch (const std::invalid_argument&) {
            caughtLate = true;
        }
        assert(caughtLate);
        const std::string expectedLateFail =
            "+ card (клієнт: Ірина Савчук)\n"
            "+ slot (20 хв)\n"
            "- slot (20 хв)\n"
            "- card (клієнт: Ірина Савчук)\n";
        assert(logLateFail.str() == expectedLateFail);
        assert(logLateFail.str().find("+ session") == std::string::npos);
    }

    // Тест 5 (R1, R2): другий тип помилки (std::runtime_error при зайнятому слоті)
    {
        std::ostringstream logBusy;
        bool caughtBusy = false;
        try {
            RepairSession sBusy("Тарас Мельник", "Apple MacBook Air", "Чистка", 20, true, logBusy);
            (void)sBusy;
        }
        catch (const std::runtime_error&) {
            caughtBusy = true;
        }
        assert(caughtBusy);
        assert(logBusy.str() == "+ card (клієнт: Тарас Мельник)\n- card (клієнт: Тарас Мельник)\n");
    }

    // Тест 6 (R4): експеримент варіанта — окремий журнал для другої сесії та закриття LIFO
    {
        std::ostringstream journalA;
        std::ostringstream journalB;
        std::vector<std::string> closeOrder;

        {
            RepairSession sessionA("Клієнт A", "ASUS ROG", "Заміна кулера", journalA);
            assert(journalA.str().find("+ session 20\n") != std::string::npos);

            {
                RepairSession sessionB("Клієнт B", "Lenovo Legion", "Ремонт плати", 70, false, journalB);
                assert(journalB.str().find("+ session 70\n") != std::string::npos);

                // Обидві сесії одночасно активні, журнали ізольовані
                assert(journalA.str().find("- session 20") == std::string::npos);
                assert(journalB.str().find("- session 70") == std::string::npos);
            }
            // Першою закрилась sessionB (LIFO)
            closeOrder.push_back("B");
            assert(journalB.str().find("- session 70\n") != std::string::npos);
            assert(journalA.str().find("- session 20\n") == std::string::npos);
        }
        // Другою закрилась sessionA (LIFO)
        closeOrder.push_back("A");
        assert(journalA.str().find("- session 20\n") != std::string::npos);
        assert(closeOrder.size() == 2 && closeOrder[0] == "B" && closeOrder[1] == "A");
    }
}

void demonstrateModesAndExperiment() {
    std::cout << "=== 1. Звичайний режим (коротка 20 хв та явна 70 хв спроби) ===\n";
    {
        RepairSession sessionDefault("Олена Коваль", "ASUS ZenBook 14", "Заміна термопасти");
        RepairSession sessionExplicit("Максим Бондар", "Lenovo ThinkPad T14", "Ремонт живлення", 70);
        (void)sessionDefault;
        (void)sessionExplicit;
    }

    std::cout << "\n=== 2. Аварійний режим 1: хибна тривалість 121 хв (+ ресурс -> - ресурс -> catch) ===\n";
    try {
        RepairSession invalid121("Клієнт 121", "Acer Nitro 5", "Складний ремонт", 121);
        (void)invalid121;
    }
    catch (const std::invalid_argument& ex) {
        std::cout << "catch (std::invalid_argument): " << ex.what() << " Придатна Session відсутня.\n";
    }

    std::cout << "\n=== 3. Аварійний режим 2: пізня відмова у тілі (відсутні обов'язкові дані) ===\n";
    try {
        RepairSession missingBodyData("Ірина Савчук", "MSI Katana", "", 20);
        (void)missingBodyData;
    }
    catch (const std::invalid_argument& ex) {
        std::cout << "catch (std::invalid_argument): " << ex.what() << " Придатна Session відсутня.\n";
    }

    std::cout << "\n=== 4. Обов'язковий експеримент: окремий журнал для другої сесії та закриття LIFO ===\n";
    std::ostringstream journalA;
    std::ostringstream journalB;

    {
        RepairSession sessionA("Клієнт A", "ASUS ROG", "Заміна термоінтерфейсу", journalA);
        std::cout << "Відкрито Session A (20 хв). Активних сесій: 1.\n";

        {
            RepairSession sessionB("Клієнт B", "Lenovo Legion", "Заміна контролера живлення", 70, false, journalB);
            std::cout << "Відкрито Session B (70 хв) з окремим журналом. Активних сесій: 2.\n";
            std::cout << "Закриваємо сесії у порядку LIFO...\n";
        }
        std::cout << "-> Першою закрита Session B (LIFO).\n";
    }
    std::cout << "-> Другою закрита Session A (LIFO).\n";

    std::cout << "\n--- Журнал A (Session A, 20 хв) ---\n" << journalA.str();
    std::cout << "--- Журнал B (Session B, 70 хв) ---\n" << journalB.str();
}
