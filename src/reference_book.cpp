#include "engine/book/events.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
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

#ifndef NDEBUG
    checkInvariants();
#endif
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

void ReferenceBook::checkInvariants() const {
// if NDEBUG defined, asserts disappear; variables are set but never read,
// so -Wall warns about it, which is why wrapping the body in this macro
// check is performed
#ifndef NDEBUG
    if (auto highestBid{bestBid()}, lowestAsk{bestAsk()};
        highestBid.has_value() && lowestAsk.has_value()) {
        assert(*highestBid < *lowestAsk);
    }

    auto checkLevel = [](const types::Side side,
                         const auto& levels) -> std::size_t {
        std::size_t count{};

        for (const auto& [price, level] : levels) {
            assert(!level.restingOrders.empty());
            std::uint64_t levelSum{};
            for (const RestingOrder& order : level.restingOrders) {
                assert(order.price == price);
                assert(order.side == side);
                assert(order.openQuantity.value > 0);

                levelSum += order.openQuantity.value;
            }

            assert(levelSum == level.total);

            count += level.restingOrders.size();
        }

        return count;
    };

    std::size_t bidsOrderCount{checkLevel(types::Side::Buy, bids_)};
    std::size_t asksOrderCount{checkLevel(types::Side::Sell, asks_)};

    assert(bidsOrderCount + asksOrderCount == index_.size());

    for (const auto& [key, locator] : index_) {
        const auto& order{*locator.iter};
        assert(order.clientId == key.clientId);
        assert(order.clientOrderId == key.clientOrderId);
        assert(order.price == locator.price);
        assert(order.side == locator.side);
    }
#endif
}
} // namespace engine::book