#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>
#include <clocale>

enum class OpStatus {
    Success,
    ReserveViolation,
    InvalidAmount,
    CapacityExceeded,
    Underflow
};

constexpr std::string_view toString(OpStatus status) noexcept {
    switch (status) {
    case OpStatus::Success:          return "Успіх";
    case OpStatus::ReserveViolation: return "Резерв";
    case OpStatus::InvalidAmount:    return "Некоректна кількість";
    case OpStatus::CapacityExceeded: return "Перевищення ліміту (100)";
    case OpStatus::Underflow:        return "Недостатньо запасу (0)";
    }
    return "Невідомо";
}

class FestivalKitInventory {
public:
    static constexpr int kMinStock = 0;
    static constexpr int kMaxStock = 100;

    FestivalKitInventory(int initialStock = 63, int reserve = 22)
        : mStock(initialStock), mReserve(reserve), mTxId(0) {
        if (mReserve < kMinStock || mStock < mReserve || mStock > kMaxStock) {
            throw std::invalid_argument("Порушено межі стану: 0 <= reserve <= stock <= 100");
        }
    }

    virtual ~FestivalKitInventory() = default;

    OpStatus assembleAndDispatch(int count) noexcept {
        if (count <= 0) {
            return OpStatus::InvalidAmount;
        }
        return applyStockDelta(-count, false);
    }

    OpStatus restock(int count) noexcept {
        if (count <= 0) {
            return OpStatus::InvalidAmount;
        }
        return applyStockDelta(+count, false);
    }

    [[nodiscard]] int stock() const noexcept {
        return mStock;
    }

    [[nodiscard]] std::uint64_t transactionId() const noexcept {
        return mTxId;
    }

protected:
    [[nodiscard]] int reserve() const noexcept {
        return mReserve;
    }

    OpStatus applyStockDelta(int delta, bool allowReserveBreach) noexcept {
        if (delta == 0) {
            return OpStatus::InvalidAmount;
        }

        const int nextStock = mStock + delta;

        if (nextStock > kMaxStock) {
            return OpStatus::CapacityExceeded;
        }
        if (nextStock < kMinStock) {
            return OpStatus::Underflow;
        }
        if (delta < 0 && !allowReserveBreach && nextStock < mReserve) {
            return OpStatus::ReserveViolation;
        }

        mStock = nextStock;
        ++mTxId;
        return OpStatus::Success;
    }

private:
    int mStock;
    int mReserve;
    std::uint64_t mTxId;
};

class FestivalReserveAssembler : public FestivalKitInventory {
public:
    using FestivalKitInventory::FestivalKitInventory;

    OpStatus dispatchFromReserve(int count) noexcept {
        if (count <= 0) {
            return OpStatus::InvalidAmount;
        }
        return applyStockDelta(-count, true);
    }

    [[nodiscard]] int availableReservePool() const noexcept {
        return stock() < reserve() ? stock() : reserve();
    }
};

void runIndependentVerificationTests() {
    bool invalidCaught = false;
    try {
        FestivalKitInventory bad(20, 22);
    }
    catch (const std::invalid_argument&) {
        invalidCaught = true;
    }
    assert(invalidCaught);

    FestivalKitInventory inv(63, 22);
    assert(inv.stock() == 63);
    assert(inv.transactionId() == 0);

    assert(inv.assembleAndDispatch(26) == OpStatus::Success);
    assert(inv.stock() == 37);
    assert(inv.transactionId() == 1);

    assert(inv.assembleAndDispatch(16) == OpStatus::ReserveViolation);
    assert(inv.stock() == 37);
    assert(inv.transactionId() == 1);

    assert(inv.assembleAndDispatch(15) == OpStatus::Success);
    assert(inv.stock() == 22);
    assert(inv.transactionId() == 2);

    assert(inv.assembleAndDispatch(0) == OpStatus::InvalidAmount);
    assert(inv.assembleAndDispatch(-5) == OpStatus::InvalidAmount);
    assert(inv.restock(80) == OpStatus::CapacityExceeded);
    assert(inv.stock() == 22);
    assert(inv.transactionId() == 2);

    assert(inv.restock(78) == OpStatus::Success);
    assert(inv.stock() == 100);
    assert(inv.transactionId() == 3);

    FestivalReserveAssembler derivedInv(22, 22);
    assert(derivedInv.availableReservePool() == 22);
    assert(derivedInv.dispatchFromReserve(22) == OpStatus::Success);
    assert(derivedInv.stock() == 0);
    assert(derivedInv.transactionId() == 1);

    assert(derivedInv.dispatchFromReserve(1) == OpStatus::Underflow);
    assert(derivedInv.stock() == 0);
    assert(derivedInv.transactionId() == 1);
}

int main() {
    setlocale(LC_ALL, "");
    runIndependentVerificationTests();

    FestivalKitInventory inv(63, 22);
    const std::vector<int> requests = { 26, 16, 15 };

    std::cout << "Початковий стан: запас = " << inv.stock()
        << ", txId = " << inv.transactionId() << "\n";

    std::vector<int> trace = { inv.stock() };
    for (int req : requests) {
        const OpStatus st = inv.assembleAndDispatch(req);
        trace.push_back(inv.stock());
        std::cout << "Списання " << req
            << " -> Код: " << toString(st)
            << " | Запас: " << inv.stock()
            << " | txId: " << inv.transactionId() << "\n";
    }

    std::cout << "Траса запасу: ";
    for (std::size_t i = 0; i < trace.size(); ++i) {
        std::cout << trace[i] << (i + 1 < trace.size() ? " -> " : "\n");
    }

#ifdef NEGATIVECOMPILETEST
    inv.mStock = 10;
    inv.applyStockDelta(-10, true);
#endif

    return 0;
}
