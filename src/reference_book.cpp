// TODO: maybe move this file under src/book; update CMakeLists.txt

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <engine/book/events.hpp>
#include <engine/book/reference_book.hpp>
#include <engine/types.hpp>
#include <optional>

namespace engine::book {
template <typename TLevels>
types::Quantity ReferenceBook::matchAgainst(
    TLevels& levels, const events::NewOrderCommand& command,
    types::OrderId aggressorId, std::vector<events::Event>& out) {
    // match logic here
    // FillEvent for incoming order (isAggressor)
    // FillEvent for resting order (!isAggressor)
    // TradeEvent
    // LevelUpdateEvent

    types::Quantity remaining{command.quantity};

    while (remaining.value > 0 && !levels.empty() &&
           !levels.key_comp()(command.price, levels.begin()->first)) {

        // best level (levels.begin()), price at best (key of the map) ,oldest
        // resting order (restingOrders.front())
        const auto best{levels.begin()};
        const types::Price tradePrice{best->first};
        Level& level{best->second};
        RestingOrder& resting{level.restingOrders.front()};

        types::Quantity fillQuantity{std::min(remaining, resting.openQuantity)};
        remaining -= fillQuantity;
        resting.openQuantity -= fillQuantity;
        level.total -= fillQuantity.value;

        out.push_back(events::FillEvent{.price = tradePrice,
                                        .orderId = aggressorId,
                                        .clientOrderId = command.clientOrderId,
                                        .clientId = command.clientId,
                                        .fillQuantity = fillQuantity,
                                        .leavesQuantity = remaining,
                                        .isAggressor = true});
        out.push_back(events::FillEvent{.price = tradePrice,
                                        .orderId = resting.orderId,
                                        .clientOrderId = resting.clientOrderId,
                                        .clientId = resting.clientId,
                                        .fillQuantity = fillQuantity,
                                        .leavesQuantity = resting.openQuantity,
                                        .isAggressor = false});
        out.push_back(events::TradeEvent{.price = tradePrice,
                                         .restingOrderId = resting.orderId,
                                         .aggressorOrderId = aggressorId,
                                         .quantity = fillQuantity,
                                         .aggressorSide = command.side});
        out.push_back(events::LevelUpdateEvent{
            .price = tradePrice, .total = level.total, .side = resting.side});

        // if resting order is filled
        if (resting.openQuantity.value == 0) {
            index_.erase({resting.clientOrderId, resting.clientId});
            level.restingOrders.pop_front();
        }

        // erase from map if level is empty
        if (level.restingOrders.empty())
            levels.erase(best);
    }

    return remaining;
}

template <typename TLevels>
void ReferenceBook::removeOrder(TLevels& levels, const Locator& locator,
                                std::vector<events::Event>& out) {
    const auto levelIter{levels.find(locator.price)};
    assert(levelIter != levels.end());
    Level& level{levelIter->second};

    level.total -= locator.iter->openQuantity.value;

    index_.erase({locator.iter->clientOrderId, locator.iter->clientId});
    level.restingOrders.erase(locator.iter);

    out.push_back(events::LevelUpdateEvent{
        .price = locator.price, .total = level.total, .side = locator.side});

    if (level.restingOrders.empty())
        levels.erase(levelIter);
}

void ReferenceBook::restOrder(const events::NewOrderCommand& command,
                              const types::OrderId orderId,
                              const types::Quantity remaining,
                              std::vector<events::Event>& out) {
    Level& level{command.side == types::Side::Buy ? bids_[command.price]
                                                  : asks_[command.price]};
    auto restingOrderIter{level.restingOrders.insert(
        level.restingOrders.end(),
        RestingOrder{.price = command.price,
                     .clientOrderId = command.clientOrderId,
                     .orderId = orderId,
                     .clientId = command.clientId,
                     .openQuantity = remaining,
                     .side = command.side})};

    level.total += remaining.value;

    OrderKey key{.clientOrderId = command.clientOrderId,
                 .clientId = command.clientId};
    Locator locator{
        .price = command.price, .iter = restingOrderIter, .side = command.side};
    index_.insert({key, locator});

    out.push_back(events::LevelUpdateEvent{
        .price = command.price, .total = level.total, .side = command.side});
}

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

    types::OrderId orderId{nextOrderId_};
    ++nextOrderId_.value;

    out.push_back(events::AcceptedEvent{.price = command.price,
                                        .orderId = orderId,
                                        .clientOrderId = command.clientOrderId,
                                        .clientId = command.clientId,
                                        .quantity = command.quantity,
                                        .side = command.side});

    types::Quantity remaining{command.side == types::Side::Buy
                                  ? matchAgainst(asks_, command, orderId, out)
                                  : matchAgainst(bids_, command, orderId, out)};

    if (remaining.value > 0) {
        if (command.tif == types::TimeInForce::Ioc)
            out.push_back(events::CancelledEvent{
                .orderId = orderId,
                .clientOrderId = command.clientOrderId,
                .clientId = command.clientId,
                .cancelledQuantity = remaining,
                .reason = types::CancelReason::IocRemainder});
        else // tif == Gfd
            restOrder(command, orderId, remaining, out);
    }

#ifndef NDEBUG
    checkInvariants();
#endif
}

void ReferenceBook::modify(const events::ModifyOrderCommand& command,
                           std::vector<events::Event>& out) {
    OrderKey key{.clientOrderId = command.clientOrderId,
                 .clientId = command.clientId};

    auto indexIter{index_.find(key)};
    if (indexIter == index_.end()) {
        out.push_back(events::ModifyRejectedEvent{
            .clientOrderId = command.clientOrderId,
            .clientId = command.clientId,
            .reason = types::RejectReason::UnknownOrder});

        return;
    }

    Locator locator{indexIter->second};
    types::OrderId orderId{locator.iter->orderId};

    if (command.side != locator.side) {
        out.push_back(events::ModifyRejectedEvent{
            .clientOrderId = command.clientOrderId,
            .clientId = command.clientId,
            .reason = types::RejectReason::InvalidSide});

        return;
    }

    bool priorityKept{command.price == locator.price &&
                      (command.quantity <= locator.iter->openQuantity)};

    out.push_back(events::ReplacedEvent{.newPrice = command.price,
                                        .orderId = orderId,
                                        .clientOrderId = command.clientOrderId,
                                        .clientId = command.clientId,
                                        .newQuantity = command.quantity,
                                        .priorityKept = priorityKept});

    if (priorityKept) {
        Level& level{command.side == types::Side::Buy ? bids_[command.price]
                                                      : asks_[command.price]};

        const types::Quantity reduction{locator.iter->openQuantity -
                                        command.quantity};
        level.total -= reduction.value;
        locator.iter->openQuantity = command.quantity;

        if (reduction.value > 0)
            out.push_back(events::LevelUpdateEvent{.price = command.price,
                                                   .total = level.total,
                                                   .side = command.side});
    } else {
        if (command.side == types::Side::Buy)
            removeOrder(bids_, locator, out);
        else
            removeOrder(asks_, locator, out);

        events::NewOrderCommand newOrderCommand{.price = command.price,
                                                .clientOrderId =
                                                    command.clientOrderId,
                                                .clientId = command.clientId,
                                                .quantity = command.quantity,
                                                .side = command.side,
                                                .tif = types::TimeInForce::Gfd};

        types::Quantity remaining{
            command.side == types::Side::Buy
                ? matchAgainst(asks_, newOrderCommand, orderId, out)
                : matchAgainst(bids_, newOrderCommand, orderId, out)};

        if (remaining.value > 0)
            restOrder(newOrderCommand, orderId, remaining, out);
    }

#ifndef NDEBUG
    checkInvariants();
#endif
}

void ReferenceBook::cancel(const events::CancelOrderCommand& command,
                           std::vector<events::Event>& out) {
    OrderKey key{.clientOrderId = command.clientOrderId,
                 .clientId = command.clientId};

    auto indexIter{index_.find(key)};
    if (indexIter == index_.end()) {
        out.push_back(events::CancelRejectedEvent{
            .clientOrderId = command.clientOrderId,
            .clientId = command.clientId,
            .reason = types::RejectReason::UnknownOrder});

        return;
    }

    Locator locator{indexIter->second};

    out.push_back(
        events::CancelledEvent{.orderId = locator.iter->orderId,
                               .clientOrderId = command.clientOrderId,
                               .clientId = command.clientId,
                               .cancelledQuantity = locator.iter->openQuantity,
                               .reason = types::CancelReason::UserRequest});

    if (locator.side == types::Side::Buy)
        removeOrder(bids_, locator, out);
    else
        removeOrder(asks_, locator, out);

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