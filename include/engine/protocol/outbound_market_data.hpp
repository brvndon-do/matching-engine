#pragma once

#include <cstddef>
#include <cstdint>
#include <engine/protocol/wire.hpp>
#include <engine/types.hpp>

namespace engine::protocol::outbound::market_data {

template <typename TStruct>
concept OutboundMarketDataWireMessage =
    wire::WireMessage<TStruct> &&
    sizeof(TStruct) == wire::kOutboundMarketDataMessageSize;

struct Trade {
    wire::OutboundMessageHeader<types::OutboundMarketDataMessageType> header{
        .type = types::OutboundMarketDataMessageType::Trade};
    types::Price price{};
    types::OrderId restingOrderId{};
    types::OrderId aggressorOrderId{};
    types::Quantity quantity{};
    types::Side aggressorSide{};
    std::byte _reserved0[19]{};
};

static_assert(offsetof(Trade, header) == 0);
static_assert(offsetof(Trade, price) == 16);
static_assert(offsetof(Trade, restingOrderId) == 24);
static_assert(offsetof(Trade, aggressorOrderId) == 32);
static_assert(offsetof(Trade, quantity) == 40);
static_assert(offsetof(Trade, aggressorSide) == 44);
static_assert(OutboundMarketDataWireMessage<Trade>);

struct SnapshotEnd {
    wire::OutboundMessageHeader<types::OutboundMarketDataMessageType> header{
        .type = types::OutboundMarketDataMessageType::SnapshotEnd};
    std::uint32_t levelsSent{};
    std::byte _reserved0[44]{};
};

static_assert(offsetof(SnapshotEnd, header) == 0);
static_assert(offsetof(SnapshotEnd, levelsSent) == 16);
static_assert(OutboundMarketDataWireMessage<SnapshotEnd>);

template <types::OutboundMarketDataMessageType Tag> struct UpdateMessage {
    wire::OutboundMessageHeader<types::OutboundMarketDataMessageType> header{
        .type = Tag};
    types::Price price{};
    std::uint64_t totalQuantity{}; // NOTE: deliberately left as std::uint64_t..
                                   // maybe create a strong type for this?
    types::Side side{};
    std::byte _reserved0[31]{};
};

using LevelUpdate =
    UpdateMessage<types::OutboundMarketDataMessageType::LevelUpdate>;
using SnapshotLevel =
    UpdateMessage<types::OutboundMarketDataMessageType::SnapshotLevel>;

static_assert(offsetof(LevelUpdate, header) == 0);
static_assert(offsetof(LevelUpdate, price) == 16);
static_assert(offsetof(LevelUpdate, totalQuantity) == 24);
static_assert(offsetof(LevelUpdate, side) == 32);
static_assert(OutboundMarketDataWireMessage<LevelUpdate>);
static_assert(OutboundMarketDataWireMessage<SnapshotLevel>);
} // namespace engine::protocol::outbound::market_data