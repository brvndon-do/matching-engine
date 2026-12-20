#pragma once

#include <cstddef>
#include <cstdint>
#include <engine/protocol/wire.hpp>
#include <engine/types.hpp>

namespace engine::protocol::outbound::reports {

template <typename TStruct>
concept OutboundReportsWireMessage =
    wire::WireMessage<TStruct> &&
    sizeof(TStruct) == wire::kOutboundReportMessageSize;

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

static_assert(offsetof(Accepted, header) == 0);
static_assert(offsetof(Accepted, clientOrderId) == 16);
static_assert(offsetof(Accepted, orderId) == 24);
static_assert(offsetof(Accepted, price) == 32);
static_assert(offsetof(Accepted, clientId) == 40);
static_assert(offsetof(Accepted, quantity) == 44);
static_assert(offsetof(Accepted, side) == 48);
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
    std::uint8_t isAggressor{};
    std::byte _reserved0[11]{};
};

static_assert(offsetof(Fill, header) == 0);
static_assert(offsetof(Fill, fillPrice) == 16);
static_assert(offsetof(Fill, clientOrderId) == 24);
static_assert(offsetof(Fill, orderId) == 32);
static_assert(offsetof(Fill, clientId) == 40);
static_assert(offsetof(Fill, fillQuantity) == 44);
static_assert(offsetof(Fill, leavesQuantity) == 48);
static_assert(offsetof(Fill, isAggressor) == 52);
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

static_assert(offsetof(Cancelled, header) == 0);
static_assert(offsetof(Cancelled, clientOrderId) == 16);
static_assert(offsetof(Cancelled, orderId) == 24);
static_assert(offsetof(Cancelled, clientId) == 32);
static_assert(offsetof(Cancelled, cancelledQuantity) == 36);
static_assert(offsetof(Cancelled, reason) == 40);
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

static_assert(offsetof(Replaced, header) == 0);
static_assert(offsetof(Replaced, clientOrderId) == 16);
static_assert(offsetof(Replaced, orderId) == 24);
static_assert(offsetof(Replaced, newPrice) == 32);
static_assert(offsetof(Replaced, clientId) == 40);
static_assert(offsetof(Replaced, newQuantity) == 44);
static_assert(offsetof(Replaced, priorityKept) == 48);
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

static_assert(
    offsetof(RejectMessage<types::OutboundReportsMessageType::Rejected>,
             header) == 0);
static_assert(
    offsetof(RejectMessage<types::OutboundReportsMessageType::Rejected>,
             clientOrderId) == 16);
static_assert(
    offsetof(RejectMessage<types::OutboundReportsMessageType::Rejected>,
             clientId) == 24);
static_assert(
    offsetof(RejectMessage<types::OutboundReportsMessageType::Rejected>,
             reason) == 28);
static_assert(OutboundReportsWireMessage<Rejected>);
static_assert(OutboundReportsWireMessage<CancelReject>);
static_assert(OutboundReportsWireMessage<ModifyReject>);
} // namespace engine::protocol::outbound::reports