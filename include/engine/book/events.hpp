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

using Event = std::variant<AcceptedEvent, RejectedEvent, LevelUpdateEvent>;
} // namespace engine::book::events