#pragma once

#include <cstddef>
#include <cstdint>
#include <engine/protocol/wire.hpp>
#include <engine/types.hpp>

namespace engine::protocol::outbound::reports {

template <typename T>
concept OutboundReportsWireMessage =
    wire::WireMessage<T> && sizeof(T) == wire::kOutboundReportMessageSize;

struct Accepted {
    wire::OutboundMessageHeader<types::OutboundReportsMessageType> header{
        .type = types::OutboundReportsMessageType::Accepted};
    types::ClientOrderId clientOrderId{};
    types::OrderId orderId{};
    types::Price price{};
    types::ClientId clientId{};
    types::Quantity quantity{};
    types::Side side{};
    std::byte _reserved0[15]{};
};

static_assert(OutboundReportsWireMessage<Accepted>);

struct Fill {
    wire::OutboundMessageHeader<types::OutboundReportsMessageType> header{
        .type = types::OutboundReportsMessageType::Fill};
    types::Price fillPrice{};
    types::ClientOrderId clientOrderId{};
    types::OrderId orderId{};
    types::ClientId clientId{};
    types::Quantity fillQuantity{};
    types::Quantity leavesQuantity{};
    std::uint8_t aggressorFlag{};
    std::byte _reserved0[11]{};
};

static_assert(OutboundReportsWireMessage<Fill>);

struct Cancelled {
    wire::OutboundMessageHeader<types::OutboundReportsMessageType> header{
        .type = types::OutboundReportsMessageType::Cancelled};
    types::ClientOrderId clientOrderId{};
    types::OrderId orderId{};
    types::ClientId clientId{};
    types::Quantity cancelledQuantity{};
    types::CancelReason reason{};
    std::byte _reserved0[23]{};
};

static_assert(OutboundReportsWireMessage<Cancelled>);

struct Replaced {
    wire::OutboundMessageHeader<types::OutboundReportsMessageType> header{
        .type = types::OutboundReportsMessageType::Replaced};
    types::ClientOrderId clientOrderId{};
    types::OrderId orderId{};
    types::Price newPrice{};
    types::ClientId clientId{};
    types::Quantity newQuantity{};
    std::uint8_t priorityKept{};
    std::byte _reserved0[15]{};
};

static_assert(OutboundReportsWireMessage<Replaced>);

template <types::OutboundReportsMessageType Tag> struct RejectMessage {
    wire::OutboundMessageHeader<types::OutboundReportsMessageType> header{
        .type = Tag};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::RejectReason reason{};
    std::byte _reserved0[35]{};
};

using Rejected = RejectMessage<types::OutboundReportsMessageType::Rejected>;
using CancelReject =
    RejectMessage<types::OutboundReportsMessageType::CancelReject>;
using ModifyReject =
    RejectMessage<types::OutboundReportsMessageType::ModifyReject>;

static_assert(OutboundReportsWireMessage<Rejected>);
static_assert(OutboundReportsWireMessage<CancelReject>);
static_assert(OutboundReportsWireMessage<ModifyReject>);
} // namespace engine::protocol::outbound::reports