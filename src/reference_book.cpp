#include "engine/book/events.hpp"
#include <engine/book/reference_book.hpp>
#include <engine/types.hpp>
#include <optional>

namespace engine::book {
void ReferenceBook::add(const events::NewOrderCommand& command,
                        std::vector<events::Event>& out) {
    if (index_.contains({.clientOrderId = command.clientOrderId,
                         .clientId = command.clientId})) {
        out.push_back(events::RejectedEvent{
            .clientOrderId = command.clientOrderId,
            .clientId = command.clientId,
            .reason = types::RejectReason::DuplicateOrderId});

        return;
    }

    out.push_back(events::AcceptedEvent{.price = command.price,
                                        .orderId = nextOrderId_,
                                        .clientOrderId = command.clientOrderId,
                                        .clientId = command.clientId,
                                        .quantity = command.quantity,
                                        .side = command.side});

    Level& level{command.side == types::Side::Buy ? bids_[command.price]
                                                  : asks_[command.price]};
    auto restingOrderIter{level.restingOrders.insert(
        level.restingOrders.end(),
        RestingOrder{.price = command.price,
                     .clientOrderId = command.clientOrderId,
                     .orderId = nextOrderId_,
                     .clientId = command.clientId,
                     .openQuantity = command.quantity,
                     .side = command.side})};
    ++nextOrderId_.value;
    level.total +=
        command.quantity
            .value; // NOTE: is there an operator to define that'll allow
                    // arithmetic operations on the strong type itself?

    OrderKey key{.clientOrderId = command.clientOrderId,
                 .clientId = command.clientId};
    Locator locator{
        .price = command.price, .iter = restingOrderIter, .side = command.side};
    index_.insert({key, locator});

    out.push_back(events::LevelUpdateEvent{
        .price = command.price, .total = level.total, .side = command.side});

    // debug only; figure out proper macro?
    // checkInvariants();
}

std::optional<types::Price> ReferenceBook::bestBid() const {
    if (bids_.empty())
        return std::nullopt;

    return bids_.begin()->first;
}

std::optional<types::Price> ReferenceBook::bestAsk() const {
    if (asks_.empty())
        return std::nullopt;

    return asks_.begin()->first;
}

std::uint64_t ReferenceBook::levelTotal(types::Side side,
                                        types::Price price) const {
    // TODO: move lambda as helper template func if pattern repeats
    auto totalIn = [price](const auto& levels) -> std::uint64_t {
        auto iter{levels.find(price)};
        return iter == levels.end() ? 0 : iter->second.total;
    };

    return side == types::Side::Buy ? totalIn(bids_) : totalIn(asks_);
}

// TODO: IMPLEMENT!
void ReferenceBook::checkInvariants() const {}
} // namespace engine::book