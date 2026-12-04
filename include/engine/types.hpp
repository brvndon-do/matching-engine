#pragma once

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

// TODO: move when phase 2 starts
struct Order {
    std::int64_t price{};
    std::uint64_t clientOrderId{};
    std::uint64_t orderId{};
    std::uint32_t instrumentId{};
    std::uint32_t quantity{};
    std::uint32_t clientId{};
    Side side{};
};

static_assert(sizeof(Order) == 40);

} // namespace engine::types