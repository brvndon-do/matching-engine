#pragma once

#include <cstddef>
#include <cstdint>
#include <engine/protocol/wire.hpp>
#include <engine/types.hpp>

namespace engine::protocol::outbound::market_data {

template <typename T>
concept OutboundMarketDataWireMessage =
    wire::WireMessage<T> && sizeof(T) == wire::kOutboundMarketDataMessageSize;

struct Trade {
    wire::OutboundMessageHeader<types::OutboundMarketDataMessageType> header{
        .type = types::OutboundMarketDataMessageType::Trade};
    std::int64_t price{};
    std::uint64_t restingOrderId{};
    std::uint64_t aggressorOrderId{};
    std::uint32_t quantity{};
    types::Side aggressorSide{};
    std::byte _reserved0[19]{};
};

static_assert(OutboundMarketDataWireMessage<Trade>);

struct SnapshotEnd {
    wire::OutboundMessageHeader<types::OutboundMarketDataMessageType> header{
        .type = types::OutboundMarketDataMessageType::SnapshotEnd};
    std::uint32_t levelsSent{};
    std::byte _reserved0[44]{};
};

static_assert(OutboundMarketDataWireMessage<SnapshotEnd>);

template <types::OutboundMarketDataMessageType Tag> struct UpdateMessage {
    wire::OutboundMessageHeader<types::OutboundMarketDataMessageType> header{
        .type = Tag};
    std::int64_t price{};
    std::uint64_t totalQuantity{};
    types::Side side{};
    std::byte _reserved0[31]{};
};

using LevelUpdate =
    UpdateMessage<types::OutboundMarketDataMessageType::LevelUpdate>;
using SnapshotLevel =
    UpdateMessage<types::OutboundMarketDataMessageType::SnapshotLevel>;

static_assert(OutboundMarketDataWireMessage<LevelUpdate>);
static_assert(OutboundMarketDataWireMessage<SnapshotLevel>);
} // namespace engine::protocol::outbound::market_data