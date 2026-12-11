#pragma once

#include <cassert>
// NOTE: clangd reports a compile error if this isn't included; used for
// deducing the spaceship operator since the result is std:;strong_ordering, but
// clangd also warns that this isn't used..
#include <compare> // IWYU pragma: keep
#include <concepts>
#include <cstdint>

namespace engine::types {
enum class Side : std::uint8_t { Buy = 0, Sell = 1 };

enum class TimeInForce : std::uint8_t {
    Gfd = 0,
    Ioc = 1,
};

// TODO: these message types are all on separate streams, so ambiguity is not a
// problem. come up with a standard on some of these values.. revisit for later

enum class InboundMessageType : char {
    New = 'N',
    Modify = 'M',
    Cancel = 'X',
    SnapshotRequest = 'S'
};

enum class OutboundReportsMessageType : char {
    Accepted = 'A',
    Rejected = 'R',
    Fill = 'F',
    Cancelled = 'X',
    Replaced = 'U',
    CancelReject = 'K',
    ModifyReject = 'M'
};

enum class OutboundMarketDataMessageType : char {
    Trade = 'T',
    LevelUpdate = 'U',
    SnapshotLevel = 'S',
    SnapshotEnd = 'E'
};

enum class RejectReason : std::uint8_t {
    UnknownInstrument = 0,
    UnknownOrder = 1,
    InvalidModify = 2,
    InvalidSide = 3,
    InvalidTif = 4,
    ZeroQuantity = 5,
    DuplicateOrderId = 6,
    PriceInvalid = 7,
    PriceOutOfBand = 8,
    PoolFull = 9
};

enum class CancelReason : std::uint8_t { UserRequest = 0, IocRemainder = 1 };

template <typename Tag, std::integral T> struct StrongType {
    T value{};
    auto operator<=>(const StrongType&) const = default;
};

using Price = StrongType<struct PriceTag, std::int64_t>;
using Quantity = StrongType<struct QuantityTag, std::uint32_t>;
using OrderId = StrongType<struct OrderIdTag, std::uint64_t>;
using ClientOrderId = StrongType<struct ClientOrderIdTag, std::uint64_t>;
using ClientId = StrongType<struct ClientIdTag, std::uint32_t>;
using InstrumentId = StrongType<struct InstrumentIdTag, std::uint32_t>;

inline constexpr Quantity& operator+=(Quantity& lhs, Quantity rhs) {
    lhs.value += rhs.value;

    return lhs;
}

inline constexpr Quantity& operator-=(Quantity& lhs, Quantity rhs) {
    assert(lhs.value >= rhs.value && "quantity underflow");
    lhs.value -= rhs.value;

    return lhs;
}

inline constexpr Quantity operator+(Quantity lhs, Quantity rhs) {
    return lhs += rhs;
}

inline constexpr Quantity operator-(Quantity lhs, Quantity rhs) {
    return lhs -= rhs;
}

} // namespace engine::types