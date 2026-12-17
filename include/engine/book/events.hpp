#pragma once

#include <engine/types.hpp>
#include <variant>

namespace engine::book::events {
struct NewOrderCommand {
    types::Price price{};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::Quantity quantity{};
    types::Side side{};
    types::TimeInForce tif{};
};

struct CancelOrderCommand {
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
};

struct ModifyOrderCommand {
    types::Price price{};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::Quantity quantity{};
    types::Side side{};
};

struct AcceptedEvent {
    types::Price price{};
    types::OrderId orderId{};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::Quantity quantity{};
    types::Side side{};
};

struct RejectedEvent {
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::RejectReason reason{};
};

struct LevelUpdateEvent {
    types::Price price{};
    std::uint64_t total{};
    types::Side side{};
};

struct FillEvent {
    types::Price price{};
    types::OrderId orderId{};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::Quantity fillQuantity{};
    types::Quantity leavesQuantity{};
    bool isAggressor{};
};

struct TradeEvent {
    types::Price price{};
    types::OrderId restingOrderId{};
    types::OrderId aggressorOrderId{};
    types::Quantity quantity{};
    types::Side aggressorSide{};
};

struct CancelledEvent {
    types::OrderId orderId{};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::Quantity cancelledQuantity{};
    types::CancelReason reason{};
};

struct CancelRejectedEvent {
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::RejectReason reason{};
};

struct ReplacedEvent {
    types::Price newPrice{};
    types::OrderId orderId{};
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::Quantity newQuantity{};
    bool priorityKept{};
};

struct ModifyRejectedEvent {
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};
    types::RejectReason reason{};
};

using Event =
    std::variant<AcceptedEvent, RejectedEvent, LevelUpdateEvent, FillEvent,
                 TradeEvent, CancelledEvent, CancelRejectedEvent, ReplacedEvent,
                 ModifyRejectedEvent>;
} // namespace engine::book::events