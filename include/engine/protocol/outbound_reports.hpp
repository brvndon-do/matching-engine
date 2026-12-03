#pragma once

#include <cstddef>
#include <cstdint>
#include <engine/protocol/wire.hpp>
#include <engine/types.hpp>

namespace engine::protocol::outbound::reports {

template <typename T>
concept OutboundReportsWireMessage =
    wire::WireMessage<T> && sizeof(T) == wire::kOutboundReportMessageSize;

struct ReportHeader {
    types::OutboundReportsMessageType type{};
    std::byte _reserved0[3]{};
    std::uint32_t instrumentId{};
    std::uint64_t sequence{};
};

struct Accepted {
    ReportHeader header{.type = types::OutboundReportsMessageType::Accepted};
    std::uint64_t orderId{};
    std::uint64_t clientOrderId{};
    std::int64_t price{};
    std::uint32_t clientId{};
    std::uint32_t quantity{};
    types::Side side{};
    std::byte _reserved0[15]{};
};

static_assert(OutboundReportsWireMessage<Accepted>);

struct Rejected {
    ReportHeader header{.type = types::OutboundReportsMessageType::Rejected};
    std::uint64_t clientOrderId{};
    std::uint32_t clientId{};
    types::RejectReason reason{};
    std::byte _reserved0[35]{};
};

static_assert(OutboundReportsWireMessage<Rejected>);

struct Fill {
    ReportHeader header{.type = types::OutboundReportsMessageType::Fill};
    std::int64_t fillPrice{};
    std::uint64_t clientOrderId{};
    std::uint64_t orderId{};
    std::uint32_t clientId{};
    std::uint32_t fillQuantity{};
    std::uint32_t leavesQuantity{};
    std::uint8_t aggressorFlag{};
    std::byte _reserved0[11]{};
};

static_assert(OutboundReportsWireMessage<Fill>);

struct Cancelled {
    ReportHeader header{.type = types::OutboundReportsMessageType::Cancelled};
    std::uint64_t clientOrderId{};
    std::uint64_t orderId{};
    std::uint32_t clientId{};
    std::uint32_t cancelledQuantity{};
    types::CancelReason reason{};
    std::byte _reserved0[23]{};
};

static_assert(OutboundReportsWireMessage<Cancelled>);

struct Replaced {
    ReportHeader header{.type = types::OutboundReportsMessageType::Replaced};
    std::uint64_t clientOrderId{};
    std::uint64_t orderId{};
    std::int64_t newPrice{};
    std::uint32_t clientId{};
    std::uint32_t newQuantity{};
    std::uint8_t priorityKept{};
    std::byte _reserved0[15]{};
};

static_assert(OutboundReportsWireMessage<Replaced>);

template <types::OutboundReportsMessageType Tag> struct RejectMessage {
    ReportHeader header{.type = Tag};
    std::uint64_t clientOrderId{};
    std::uint32_t clientId{};
    types::RejectReason reason{};
    std::byte _reserved0[35]{};
};

using CancelReject =
    RejectMessage<types::OutboundReportsMessageType::CancelReject>;
using ModifyReject =
    RejectMessage<types::OutboundReportsMessageType::ModifyReject>;

static_assert(OutboundReportsWireMessage<CancelReject>);
static_assert(OutboundReportsWireMessage<ModifyReject>);
} // namespace engine::protocol::outbound::reports