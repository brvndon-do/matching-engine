#pragma once

#include <cstddef>
#include <engine/protocol/wire.hpp>
#include <engine/types.hpp>

namespace engine::protocol::inbound {

template <typename T>
concept InboundWireMessage =
    wire::WireMessage<T> && sizeof(T) == wire::kInboundMessageSize;

template <types::InboundMessageType Tag> struct OrderMessage {
    static constexpr types::InboundMessageType kType{Tag};

    types::InboundMessageType type{Tag};
    types::Side side{};
    types::TimeInForce tif{};
    std::byte _reserved0[1]{};
    types::ClientId clientId{};
    types::ClientOrderId clientOrderId{};
    types::InstrumentId instrumentId{};
    types::Quantity quantity{};
    types::Price price{};
};

using NewOrder = OrderMessage<types::InboundMessageType::New>;
using ModifyOrder = OrderMessage<types::InboundMessageType::Modify>;

static_assert(offsetof(NewOrder, type) == 0);
static_assert(offsetof(NewOrder, side) == 1);
static_assert(offsetof(NewOrder, tif) == 2);
static_assert(offsetof(NewOrder, clientId) == 4);
static_assert(offsetof(NewOrder, clientOrderId) == 8);
static_assert(offsetof(NewOrder, instrumentId) == 16);
static_assert(offsetof(NewOrder, quantity) == 20);
static_assert(offsetof(NewOrder, price) == 24);
static_assert(InboundWireMessage<NewOrder>);
static_assert(InboundWireMessage<ModifyOrder>);

struct CancelOrder {
    types::InboundMessageType type{types::InboundMessageType::Cancel};
    std::byte _reserved0[3]{};
    types::ClientId clientId{};
    types::ClientOrderId clientOrderId{};
    types::InstrumentId instrumentId{};
    std::byte _reserved1[12]{};
};

static_assert(offsetof(CancelOrder, type) == 0);
static_assert(offsetof(CancelOrder, clientId) == 4);
static_assert(offsetof(CancelOrder, clientOrderId) == 8);
static_assert(offsetof(CancelOrder, instrumentId) == 16);
static_assert(InboundWireMessage<CancelOrder>);

struct SnapshotRequest {
    types::InboundMessageType type{types::InboundMessageType::SnapshotRequest};
    std::byte _reserved0[3]{};
    types::InstrumentId instrumentId{};
    std::byte _reserved1[24]{};
};

static_assert(offsetof(SnapshotRequest, type) == 0);
static_assert(offsetof(SnapshotRequest, instrumentId) == 4);
static_assert(InboundWireMessage<SnapshotRequest>);
} // namespace engine::protocol::inbound