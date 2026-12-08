#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <optional>
#include <string_view>
#include <vector>
#include <clocale>

enum class BookingStatus {
    Ok,
    EmptyOrInvertedRange,
    OutOfDayBounds,
    SlotOverlap,
    DuplicateId,
    SlotNotFound,
    DuplicateBatchTarget
};

constexpr std::string_view toString(BookingStatus status) noexcept {
    switch (status) {
    case BookingStatus::Ok:                   return "Ok (Успіх)";
    case BookingStatus::EmptyOrInvertedRange: return "EmptyOrInvertedRange (Порожній або інвертований інтервал)";
    case BookingStatus::OutOfDayBounds:       return "OutOfDayBounds (Вихід за межі дня [480, 1200))";
    case BookingStatus::SlotOverlap:          return "SlotOverlap (Перетин з існуючим слотом)";
    case BookingStatus::DuplicateId:          return "DuplicateId (Дублювання ID)";
    case BookingStatus::SlotNotFound:         return "SlotNotFound (ID не знайдено)";
    case BookingStatus::DuplicateBatchTarget: return "DuplicateBatchTarget (Однаковий ID у пакеті)";
    }
    return "Unknown";
}

class TimeSlot;

struct SlotFactoryResult {
    std::optional<TimeSlot> slot;
    BookingStatus status;
};

class TimeSlot {
public:
    static constexpr int kDefaultDayStart = 480;
    static constexpr int kDefaultDayEnd = 1200;

    // R2: Фабрика формує валідний слот або повертає явну помилку
    [[nodiscard]] static SlotFactoryResult create(
        int id,
        int start,
        int end,
        int dayStart = kDefaultDayStart,
        int dayEnd = kDefaultDayEnd) noexcept {
        if (id <= 0 || start >= end) {
            return { std::nullopt, BookingStatus::EmptyOrInvertedRange };
        }
        if (start < dayStart || end > dayEnd) {
            return { std::nullopt, BookingStatus::OutOfDayBounds };
        }
        return { TimeSlot(id, start, end), BookingStatus::Ok };
    }

    [[nodiscard]] int id() const noexcept { return mId; }
    [[nodiscard]] int start() const noexcept { return mStart; }
    [[nodiscard]] int end() const noexcept { return mEnd; }
    [[nodiscard]] int duration() const noexcept { return mEnd - mStart; }

    // R1: Семантика напіввідкритих меж [start, end)
    [[nodiscard]] bool overlapsWith(const TimeSlot& other) const noexcept {
        return mStart < other.mEnd && other.mStart < mEnd;
    }

    [[nodiscard]] int overlapMinutesWith(const TimeSlot& other) const noexcept {
        if (!overlapsWith(other)) {
            return 0;
        }
        const int maxStart = std::max(mStart, other.mStart);
        const int minEnd = std::min(mEnd, other.mEnd);
        return std::max(0, minEnd - maxStart);
    }

    bool operator==(const TimeSlot&) const noexcept = default;

private:
    TimeSlot(int id, int start, int end) noexcept
        : mId(id), mStart(start), mEnd(end) {
    }

    int mId;
    int mStart;
    int mEnd;
};

struct BookingOutcome {
    BookingStatus status;
    int overlapMinutes = 0;
};

struct MoveRequest {
    int id;
    int newStart;
    int newEnd;
};

struct BatchOutcome {
    BookingStatus status;
    int failedId = 0;
    int overlapMinutes = 0;
};

class FieldPostScheduler {
public:
    explicit FieldPostScheduler(
        int dayStart = TimeSlot::kDefaultDayStart,
        int dayEnd = TimeSlot::kDefaultDayEnd) noexcept
        : mDayStart(dayStart), mDayEnd(dayEnd) {
    }

    // R3: Публічні операції не відкривають запис у внутрішній контейнер mSlots
    [[nodiscard]] BookingOutcome book(int id, int start, int end) {
        const SlotFactoryResult created = TimeSlot::create(id, start, end, mDayStart, mDayEnd);
        if (!created.slot.has_value()) {
            return { created.status, 0 };
        }
        if (mSlots.contains(id)) {
            return { BookingStatus::DuplicateId, 0 };
        }

        const TimeSlot& candidate = *created.slot;
        for (const auto& [existingId, existingSlot] : mSlots) {
            if (candidate.overlapsWith(existingSlot)) {
                return { BookingStatus::SlotOverlap, candidate.overlapMinutesWith(existingSlot) };
            }
        }

        mSlots.emplace(id, candidate);
        return { BookingStatus::Ok, 0 };
    }

    // R4: Збереження попереднього стану після невдалого переносу
    [[nodiscard]] BookingOutcome reschedule(int id, int newStart, int newEnd) {
        const SlotFactoryResult created = TimeSlot::create(id, newStart, newEnd, mDayStart, mDayEnd);
        if (!created.slot.has_value()) {
            return { created.status, 0 };
        }

        auto it = mSlots.find(id);
        if (it == mSlots.end()) {
            return { BookingStatus::SlotNotFound, 0 };
        }

        const TimeSlot& candidate = *created.slot;
        for (const auto& [existingId, existingSlot] : mSlots) {
            if (existingId == id) {
                continue;
            }
            if (candidate.overlapsWith(existingSlot)) {
                return { BookingStatus::SlotOverlap, candidate.overlapMinutesWith(existingSlot) };
            }
        }

        it->second = candidate;
        return { BookingStatus::Ok, 0 };
    }

    // R5 (Обов'язковий експеримент): Пакетна перевірка двох переносів
    [[nodiscard]] BatchOutcome reschedulePair(const MoveRequest& first, const MoveRequest& second) {
        if (first.id == second.id) {
            return { BookingStatus::DuplicateBatchTarget, first.id, 0 };
        }

        const SlotFactoryResult createdFirst =
            TimeSlot::create(first.id, first.newStart, first.newEnd, mDayStart, mDayEnd);
        if (!createdFirst.slot.has_value()) {
            return { createdFirst.status, first.id, 0 };
        }

        const SlotFactoryResult createdSecond =
            TimeSlot::create(second.id, second.newStart, second.newEnd, mDayStart, mDayEnd);
        if (!createdSecond.slot.has_value()) {
            return { createdSecond.status, second.id, 0 };
        }

        auto itFirst = mSlots.find(first.id);
        if (itFirst == mSlots.end()) {
            return { BookingStatus::SlotNotFound, first.id, 0 };
        }

        auto itSecond = mSlots.find(second.id);
        if (itSecond == mSlots.end()) {
            return { BookingStatus::SlotNotFound, second.id, 0 };
        }

        const TimeSlot& candFirst = *createdFirst.slot;
        const TimeSlot& candSecond = *createdSecond.slot;

        // Перевірка взаємного перетину двох нових слотів між собою
        if (candFirst.overlapsWith(candSecond)) {
            return {
                BookingStatus::SlotOverlap,
                second.id,
                candFirst.overlapMinutesWith(candSecond)
            };
        }

        // Перевірка перетину з рештою розкладу (без змін стану до повного завершення)
        for (const auto& [existingId, existingSlot] : mSlots) {
            if (existingId == first.id || existingId == second.id) {
                continue;
            }
            if (candFirst.overlapsWith(existingSlot)) {
                return {
                    BookingStatus::SlotOverlap,
                    first.id,
                    candFirst.overlapMinutesWith(existingSlot)
                };
            }
            if (candSecond.overlapsWith(existingSlot)) {
                return {
                    BookingStatus::SlotOverlap,
                    second.id,
                    candSecond.overlapMinutesWith(existingSlot)
                };
            }
        }

        // Атомарна фіксація обох переносів
        itFirst->second = candFirst;
        itSecond->second = candSecond;
        return { BookingStatus::Ok, 0, 0 };
    }

    // R3, R4: Незалежний знімок поточного стану
    [[nodiscard]] std::vector<TimeSlot> snapshot() const {
        std::vector<TimeSlot> result;
        result.reserve(mSlots.size());
        for (const auto& [id, slot] : mSlots) {
            result.push_back(slot);
        }
        return result;
    }

private:
    int mDayStart;
    int mDayEnd;
    std::map<int, TimeSlot> mSlots;
};

void printSnapshot(std::string_view title, const std::vector<TimeSlot>& snap) {
    std::cout << title << ":\n";
    for (const TimeSlot& s : snap) {
        std::cout << "  ID " << s.id() << " [" << s.start() << ", " << s.end() << ")\n";
    }
}

void runVerificationTests() {
    // R1, R2: Перевірка фабрики та напіввідкритих меж
    assert(TimeSlot::create(1, 600, 600).status == BookingStatus::EmptyOrInvertedRange);
    assert(TimeSlot::create(1, 610, 600).status == BookingStatus::EmptyOrInvertedRange);
    assert(TimeSlot::create(1, 479, 520).status == BookingStatus::OutOfDayBounds);
    assert(TimeSlot::create(1, 1150, 1201).status == BookingStatus::OutOfDayBounds);
    assert(TimeSlot::create(1, 480, 1200).status == BookingStatus::Ok);

    FieldPostScheduler scheduler(480, 1200);
    assert(scheduler.book(1, 530, 580).status == BookingStatus::Ok);
    assert(scheduler.book(2, 650, 710).status == BookingStatus::Ok);

    // Знімок 1 (початковий)
    std::vector<TimeSlot> snapBefore = scheduler.snapshot();
    assert(snapBefore.size() == 2);
    assert(snapBefore[0].start() == 530 && snapBefore[0].end() == 580);
    assert(snapBefore[1].start() == 650 && snapBefore[1].end() == 710);

    // R4: Три категорії конфлікту
    // Категорія 1: Вихід за межі дня / некоректний інтервал
    assert(scheduler.reschedule(1, 450, 500).status == BookingStatus::OutOfDayBounds);
    assert(scheduler.reschedule(1, 550, 550).status == BookingStatus::EmptyOrInvertedRange);
    // Категорія 2: Неіснуючий ID
    assert(scheduler.reschedule(99, 500, 520).status == BookingStatus::SlotNotFound);
    // Категорія 3: Часовий перетин (перша спроба варіанта: [635, 670) перетинає [650, 710) на 20 хв)
    const BookingOutcome attempt1 = scheduler.reschedule(1, 635, 670);
    assert(attempt1.status == BookingStatus::SlotOverlap);
    assert(attempt1.overlapMinutes == 20);

    // Стан ID 1 не змінився після невдалого переносу
    assert(scheduler.snapshot()[0].start() == 530 && scheduler.snapshot()[0].end() == 580);

    // Друга спроба варіанта: [590, 650) стикається з [650, 710) без перетину
    const BookingOutcome attempt2 = scheduler.reschedule(1, 590, 650);
    assert(attempt2.status == BookingStatus::Ok);
    assert(attempt2.overlapMinutes == 0);

    // Знімок 2 (фінальний після базової перевірки)
    const std::vector<TimeSlot> snapAfter = scheduler.snapshot();
    assert(snapAfter[0].start() == 590 && snapAfter[0].end() == 650);
    assert(snapAfter[1].start() == 650 && snapAfter[1].end() == 710);

    // R4: Незалежність знімків (snapBefore не змінився, редагування snapBefore не змінює scheduler)
    assert(snapBefore[0].start() == 530 && snapBefore[0].end() == 580);
    snapBefore.clear();
    assert(scheduler.snapshot().size() == 2);

    // R5 (Обов'язковий експеримент): Пакетна перевірка двох переносів
    // Сценарій відмови: ID 1 -> [500, 560) валідний, але ID 2 -> [550, 620) конфліктує з новим ID 1 (10 хв)
    const BatchOutcome batchFail = scheduler.reschedulePair(
        MoveRequest{ 1, 500, 560 },
        MoveRequest{ 2, 550, 620 }
    );
    assert(batchFail.status == BookingStatus::SlotOverlap);
    assert(batchFail.failedId == 2);
    assert(batchFail.overlapMinutes == 10);

    // Обидва старі записи залишилися незмінними
    const std::vector<TimeSlot> afterFailedBatch = scheduler.snapshot();
    assert(afterFailedBatch[0].start() == 590 && afterFailedBatch[0].end() == 650);
    assert(afterFailedBatch[1].start() == 650 && afterFailedBatch[1].end() == 710);

    // Успішний пакетний перенос на окремому екземплярі
    FieldPostScheduler batchSuccessScheduler(480, 1200);
    assert(batchSuccessScheduler.book(1, 590, 650).status == BookingStatus::Ok);
    assert(batchSuccessScheduler.book(2, 650, 710).status == BookingStatus::Ok);
    const BatchOutcome batchOk = batchSuccessScheduler.reschedulePair(
        MoveRequest{ 1, 500, 560 },
        MoveRequest{ 2, 560, 620 }
    );
    assert(batchOk.status == BookingStatus::Ok);
    assert(batchSuccessScheduler.snapshot()[0].start() == 500);
    assert(batchSuccessScheduler.snapshot()[1].start() == 560);
}

int main() {
    setlocale(LC_ALL, "");
    runVerificationTests();

    FieldPostScheduler scheduler(480, 1200);
    (void)scheduler.book(1, 530, 580);
    (void)scheduler.book(2, 650, 710);

    const std::vector<TimeSlot> snap1 = scheduler.snapshot();
    printSnapshot("Знімок 1 (початковий)", snap1);

    const BookingOutcome res1 = scheduler.reschedule(1, 635, 670);
    std::cout << "Спроба 1 (ID 1 -> [635, 670)): " << toString(res1.status)
        << ", перетин = " << res1.overlapMinutes << " хв\n";

    const BookingOutcome res2 = scheduler.reschedule(1, 590, 650);
    std::cout << "Спроба 2 (ID 1 -> [590, 650)): " << toString(res2.status)
        << ", перетин = " << res2.overlapMinutes << " хв\n";

    const std::vector<TimeSlot> snap2 = scheduler.snapshot();
    printSnapshot("Знімок 2 (після базової перевірки)", snap2);

    const BatchOutcome batchRes = scheduler.reschedulePair(
        MoveRequest{ 1, 500, 560 },
        MoveRequest{ 2, 550, 620 }
    );
    std::cout << "Пакетний перенос (ID 1 -> [500, 560), ID 2 -> [550, 620)): "
        << toString(batchRes.status)
        << " (ID " << batchRes.failedId
        << ", перетин = " << batchRes.overlapMinutes << " хв)\n";

    printSnapshot("Фінальний стан після відхиленого пакета", scheduler.snapshot());

    return 0;
}
