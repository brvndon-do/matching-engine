#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <engine/book/events.hpp>
#include <engine/book/reference_book.hpp>
#include <engine/types.hpp>
#include <optional>
#include <variant>
#include <vector>

namespace book = engine::book;
namespace events = engine::book::events;
namespace types = engine::types;

namespace {

// builds order
events::NewOrderCommand
makeOrder(types::Side side, types::Price price, types::ClientId clientId,
          types::ClientOrderId clientOrderId, types::Quantity quantity,
          types::TimeInForce tif = types::TimeInForce::Gfd) {
    return {.price = price,
            .clientOrderId = clientOrderId,
            .clientId = clientId,
            .quantity = quantity,
            .side = side,
            .tif = tif};
}

// builds cancel order
events::CancelOrderCommand cancelOrder(types::ClientId clientId,
                                       types::ClientOrderId clientOrderId) {
    return {.clientOrderId = clientOrderId, .clientId = clientId};
}

// builds modify order
events::ModifyOrderCommand modifyOrder(types::Price price,
                                       types::ClientId clientId,
                                       types::ClientOrderId clientOrderId,
                                       types::Quantity quantity,
                                       types::Side side) {
    return {.price = price,
            .clientOrderId = clientOrderId,
            .clientId = clientId,
            .quantity = quantity,
            .side = side};
}

template <typename T>
const T& eventAt(const std::vector<events::Event>& out, std::size_t index) {
    REQUIRE(index < out.size());
    REQUIRE(std::holds_alternative<T>(out[index]));
    return std::get<T>(out[index]);
}

} // namespace

TEST_CASE("engine::reference_book add orders", "[reference_book]") {
    book::ReferenceBook rb{};
    std::vector<events::Event> out;

    SECTION("one buy order is accepted and rests") {
        rb.add(makeOrder(types::Side::Buy, {100}, {2}, {1}, {10}), out);

        REQUIRE(out.size() == 2);

        const auto& accepted{eventAt<events::AcceptedEvent>(out, 0)};
        CHECK(accepted.orderId == types::OrderId{1});
        CHECK(accepted.clientId == types::ClientId{2});
        CHECK(accepted.clientOrderId == types::ClientOrderId{1});
        CHECK(accepted.price == types::Price{100});
        CHECK(accepted.quantity == types::Quantity{10});
        CHECK(accepted.side == types::Side::Buy);

        const auto& update{eventAt<events::LevelUpdateEvent>(out, 1)};
        CHECK(update.side == types::Side::Buy);
        CHECK(update.price == types::Price{100});
        CHECK(update.total == 10);

        CHECK(rb.bestBid() == types::Price{100});
        CHECK(rb.bestAsk() == std::nullopt);
        CHECK(rb.levelTotal(types::Side::Buy, {100}) == 10);
    }

    SECTION("two buys at the same price share one level") {
        rb.add(makeOrder(types::Side::Buy, {100}, {1}, {1}, {3}), out);
        rb.add(makeOrder(types::Side::Buy, {100}, {2}, {1}, {5}), out);

        REQUIRE(out.size() == 4);

        // each level update reports the running total after that add
        CHECK(eventAt<events::LevelUpdateEvent>(out, 1).total == 3);
        CHECK(eventAt<events::LevelUpdateEvent>(out, 3).total == 8);

        CHECK(rb.bestBid() == types::Price{100});
        CHECK(rb.levelTotal(types::Side::Buy, {100}) == 8);
    }

    SECTION("best bid is the highest buy, best ask is the lowest sell") {
        rb.add(makeOrder(types::Side::Buy, {97}, {1}, {1}, {10}), out);
        rb.add(makeOrder(types::Side::Buy, {99}, {1}, {2}, {10}), out);
        rb.add(makeOrder(types::Side::Buy, {98}, {1}, {3}, {10}), out);
        rb.add(makeOrder(types::Side::Sell, {103}, {1}, {4}, {10}), out);
        rb.add(makeOrder(types::Side::Sell, {101}, {1}, {5}, {10}), out);
        rb.add(makeOrder(types::Side::Sell, {102}, {1}, {6}, {10}), out);

        REQUIRE(out.size() == 12);
        for (std::size_t i = 0; i < out.size(); i += 2) {
            CHECK(std::holds_alternative<events::AcceptedEvent>(out[i]));
            CHECK(std::holds_alternative<events::LevelUpdateEvent>(out[i + 1]));
        }

        CHECK(rb.bestBid() == types::Price{99});
        CHECK(rb.bestAsk() == types::Price{101});
        CHECK(rb.levelTotal(types::Side::Buy, {97}) == 10);
        CHECK(rb.levelTotal(types::Side::Sell, {103}) == 10);
    }

    SECTION("order ids are assigned 1, 2, 3 in arrival order") {
        rb.add(makeOrder(types::Side::Buy, {100}, {1}, {1}, {10}), out);
        rb.add(makeOrder(types::Side::Sell, {105}, {1}, {2}, {10}), out);
        rb.add(makeOrder(types::Side::Buy, {99}, {1}, {3}, {10}), out);

        REQUIRE(out.size() == 6);
        CHECK(eventAt<events::AcceptedEvent>(out, 0).orderId ==
              types::OrderId{1});
        CHECK(eventAt<events::AcceptedEvent>(out, 2).orderId ==
              types::OrderId{2});
        CHECK(eventAt<events::AcceptedEvent>(out, 4).orderId ==
              types::OrderId{3});
    }

    SECTION("duplicate (clientId, clientOrderId) is rejected") {
        const auto order{makeOrder(types::Side::Buy, {100}, {1}, {1}, {10})};

        rb.add(order, out);
        rb.add(order, out);

        // Accepted + LevelUpdate for the first add, then only a Rejected
        REQUIRE(out.size() == 3);

        const auto& rejected{eventAt<events::RejectedEvent>(out, 2)};
        CHECK(rejected.clientId == types::ClientId{1});
        CHECK(rejected.clientOrderId == types::ClientOrderId{1});
        CHECK(rejected.reason == types::RejectReason::DuplicateOrderId);

        CHECK(rb.levelTotal(types::Side::Buy, {100}) == 10);

        rb.add(makeOrder(types::Side::Buy, {100}, {1}, {2}, {10}), out);
        CHECK(eventAt<events::AcceptedEvent>(out, 3).orderId ==
              types::OrderId{2});
    }

    SECTION("same clientOrderId from different clients is accepted") {
        rb.add(makeOrder(types::Side::Buy, {100}, {1}, {7}, {10}), out);
        rb.add(makeOrder(types::Side::Buy, {100}, {2}, {7}, {10}), out);
        rb.add(makeOrder(types::Side::Buy, {100}, {3}, {7}, {10}), out);

        REQUIRE(out.size() == 6);
        for (std::size_t i = 0; i < out.size(); i += 2) {
            CHECK(std::holds_alternative<events::AcceptedEvent>(out[i]));
        }

        CHECK(rb.levelTotal(types::Side::Buy, {100}) == 30);
    }
}

TEST_CASE("engine::reference_book match orders", "[reference_book]") {
    const types::Price price{100};

    book::ReferenceBook rb{};
    std::vector<events::Event> out;

    SECTION("exact fill") {
        const types::Quantity quantity{10};

        // sell of 10 at 100 (order id 1)
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, quantity), out);
        out.clear(); // clears the event stream after sell order
        // buy of 10 at 100 (order id 2)
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, quantity), out);

        // Accepted, Fill (buy), Fill (sell), Trade, LevelUpdate
        REQUIRE(out.size() == 5);
        eventAt<events::AcceptedEvent>(out, 0);
        const auto& fillBuy{eventAt<events::FillEvent>(out, 1)};
        const auto& fillSell{eventAt<events::FillEvent>(out, 2)};
        const auto& trade{eventAt<events::TradeEvent>(out, 3)};
        const auto& levelUpdate{eventAt<events::LevelUpdateEvent>(out, 4)};

        CHECK(fillBuy.orderId == types::OrderId{2});
        CHECK(fillBuy.clientId == types::ClientId{2});
        CHECK(fillBuy.clientOrderId == types::ClientOrderId{3});
        CHECK(fillBuy.price == price);
        CHECK(fillBuy.fillQuantity == quantity);
        CHECK(fillBuy.leavesQuantity == types::Quantity{0});
        CHECK(fillBuy.isAggressor == true);

        CHECK(fillSell.orderId == types::OrderId{1});
        CHECK(fillSell.clientId == types::ClientId{1});
        CHECK(fillSell.clientOrderId == types::ClientOrderId{2});
        CHECK(fillSell.price == price);
        CHECK(fillSell.fillQuantity == quantity);
        CHECK(fillSell.leavesQuantity == types::Quantity{0});
        CHECK(fillSell.isAggressor == false);

        CHECK(trade.price == price);
        CHECK(trade.quantity == quantity);
        CHECK(trade.restingOrderId == types::OrderId{1});
        CHECK(trade.aggressorOrderId == types::OrderId{2});
        CHECK(trade.aggressorSide == types::Side::Buy);

        CHECK(levelUpdate.side == types::Side::Sell);
        CHECK(levelUpdate.price == price);
        CHECK(levelUpdate.total == 0);

        // both orders are gone: the book is empty
        CHECK(rb.bestBid() == std::nullopt);
        CHECK(rb.bestAsk() == std::nullopt);
    }

    SECTION("partial fill of the resting order") {
        // sell of 10 at 100
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {10}), out);
        out.clear();
        // buy of 4 at 100
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {4}), out);

        // no second LevelUpdate: the buy was fully filled and did not rest
        REQUIRE(out.size() == 5);
        CHECK(eventAt<events::FillEvent>(out, 1).leavesQuantity ==
              types::Quantity{0});
        CHECK(eventAt<events::FillEvent>(out, 2).leavesQuantity ==
              types::Quantity{6});
        CHECK(eventAt<events::LevelUpdateEvent>(out, 4).total == 6);

        CHECK(rb.bestBid() == std::nullopt);
        CHECK(rb.bestAsk() == price);
        CHECK(rb.levelTotal(types::Side::Sell, price) == 6);
    }

    SECTION("partial match keeps its place in queue") {
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {10}), out);
        rb.add(makeOrder(types::Side::Sell, price, {2}, {3}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, price, {3}, {4}, {4}), out);
        out.clear();
        rb.add(makeOrder(types::Side::Buy, price, {4}, {5}, {3}), out);

        REQUIRE(out.size() == 5);

        const auto& restingFillEvent{eventAt<events::FillEvent>(out, 2)};
        CHECK(restingFillEvent.clientId == types::ClientId{1});
        CHECK(restingFillEvent.leavesQuantity == types::Quantity{3});
    }

    SECTION("leftover rests") {
        // sell of 4 at 100
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {4}), out);
        out.clear();
        // buy of 100 at 100
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {100}), out);

        // Accepted, Fill, Fill, Trade, LevelUpdate (sell, 0), LevelUpdate (buy)
        REQUIRE(out.size() == 6);
        const auto& sellUpdate{eventAt<events::LevelUpdateEvent>(out, 4)};
        CHECK(sellUpdate.side == types::Side::Sell);
        CHECK(sellUpdate.total == 0);

        const auto& buyUpdate{eventAt<events::LevelUpdateEvent>(out, 5)};
        CHECK(buyUpdate.side == types::Side::Buy);
        CHECK(buyUpdate.price == price);
        CHECK(buyUpdate.total == 96);

        CHECK(rb.bestBid() == price);
        CHECK(rb.bestAsk() == std::nullopt);
        CHECK(rb.levelTotal(types::Side::Buy, price) == 96);
    }

    SECTION("trade happens at the resting price") {
        const types::Price buyPrice{105};
        const types::Price& sellPrice{price};

        // sell of 10 at 100
        rb.add(makeOrder(types::Side::Sell, sellPrice, {2}, {3}, {10}), out);
        out.clear();
        // buy of 10 at 105
        rb.add(makeOrder(types::Side::Buy, buyPrice, {1}, {2}, {10}), out);

        REQUIRE(out.size() == 5);
        CHECK(eventAt<events::FillEvent>(out, 1).price == sellPrice);
        CHECK(eventAt<events::FillEvent>(out, 2).price == sellPrice);
        CHECK(eventAt<events::TradeEvent>(out, 3).price == sellPrice);

        // the buy was fully filled, so nothing rests at 105
        CHECK(rb.bestBid() == std::nullopt);
    }

    SECTION("walk several levels") {
        // asks at 100, 101, 102
        rb.add(makeOrder(types::Side::Sell, {100}, {1}, {2}, {2}), out);
        rb.add(makeOrder(types::Side::Sell, {101}, {2}, {3}, {3}), out);
        rb.add(makeOrder(types::Side::Sell, {102}, {3}, {4}, {10}), out);

        out.clear();

        // buy of 6 at 101. should fill 2 at 100 and 3 at 101, with 1 left
        // remaining. ask 102 is not filled because it does not cross.
        rb.add(makeOrder(types::Side::Buy, {101}, {4}, {5}, {6}), out);

        // Accepted, 4 events per match (x2), LevelUpdate for the resting buy
        REQUIRE(out.size() == 10);

        const auto& firstTrade{eventAt<events::TradeEvent>(out, 3)};
        CHECK(firstTrade.price == types::Price{100});
        CHECK(firstTrade.quantity == types::Quantity{2});

        const auto& secondTrade{eventAt<events::TradeEvent>(out, 7)};
        CHECK(secondTrade.price == types::Price{101});
        CHECK(secondTrade.quantity == types::Quantity{3});

        CHECK(rb.bestBid() == types::Price{101});
        CHECK(rb.bestAsk() == types::Price{102});

        CHECK(rb.levelTotal(types::Side::Buy, {101}) == 1);
        CHECK(rb.levelTotal(types::Side::Sell, {102}) == 10);
    }

    SECTION("oldest first") {
        // 2 sells at 100; the first one added is filled
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);
        rb.add(makeOrder(types::Side::Sell, price, {2}, {3}, {1}), out);

        out.clear();

        rb.add(makeOrder(types::Side::Buy, price, {4}, {5}, {1}), out);

        // the resting Fill belongs to the first sell: clientId 1,
        // clientOrderId 2
        REQUIRE(out.size() == 5);
        const auto& fillSell{eventAt<events::FillEvent>(out, 2)};

        CHECK(fillSell.clientId == types::ClientId{1});
        CHECK(fillSell.clientOrderId == types::ClientOrderId{2});

        // the second sell is still resting
        CHECK(rb.levelTotal(types::Side::Sell, price) == 1);
    }

    SECTION("filled order's Id can be reused") {
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {1}), out);

        out.clear();

        // same (clientId, clientOrderId) is accepted again; only live orders
        // count as duplicates
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);

        // a reused client id still gets a fresh engine order id
        CHECK(eventAt<events::AcceptedEvent>(out, 0).orderId ==
              types::OrderId{3});

        CHECK(rb.levelTotal(types::Side::Sell, price) == 1);
    }

    SECTION("tests sell as the aggressor") {
        // bids at 99 and 100; the worse price is added first
        rb.add(makeOrder(types::Side::Buy, {99}, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, {100}, {2}, {3}, {5}), out);

        out.clear();

        // sell of 7 at 99. should fill 5 at 100, then 2 at 99
        rb.add(makeOrder(types::Side::Sell, {99}, {3}, {4}, {7}), out);

        // Accepted, 4 events per match (x2); the sell is filled, so no rest
        REQUIRE(out.size() == 9);

        const auto& firstTrade{eventAt<events::TradeEvent>(out, 3)};
        CHECK(firstTrade.price == types::Price{100});
        CHECK(firstTrade.quantity == types::Quantity{5});
        CHECK(firstTrade.restingOrderId == types::OrderId{2});
        CHECK(firstTrade.aggressorOrderId == types::OrderId{3});
        CHECK(firstTrade.aggressorSide == types::Side::Sell);

        const auto& firstUpdate{eventAt<events::LevelUpdateEvent>(out, 4)};
        CHECK(firstUpdate.side == types::Side::Buy);
        CHECK(firstUpdate.price == types::Price{100});
        CHECK(firstUpdate.total == 0);

        const auto& secondTrade{eventAt<events::TradeEvent>(out, 7)};
        CHECK(secondTrade.price == types::Price{99});
        CHECK(secondTrade.quantity == types::Quantity{2});
        CHECK(secondTrade.restingOrderId == types::OrderId{1});
        CHECK(secondTrade.aggressorSide == types::Side::Sell);

        const auto& secondUpdate{eventAt<events::LevelUpdateEvent>(out, 8)};
        CHECK(secondUpdate.side == types::Side::Buy);
        CHECK(secondUpdate.price == types::Price{99});
        CHECK(secondUpdate.total == 3);

        CHECK(rb.bestBid() == types::Price{99});
        CHECK(rb.bestAsk() == std::nullopt);
        CHECK(rb.levelTotal(types::Side::Buy, {99}) == 3);
    }
}

TEST_CASE("engine::reference_book ioc orders", "[reference_book]") {
    const types::Price price{100};

    book::ReferenceBook rb{};
    std::vector<events::Event> out;

    SECTION("fully filled") {
        // add gfd order
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);
        out.clear();
        // add ioc order
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {1},
                         types::TimeInForce::Ioc),
               out);

        REQUIRE(out.size() == 5);
    }

    SECTION("partly filled") {
        // add gfd order
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {5}), out);
        out.clear();
        // add ioc order
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {10},
                         types::TimeInForce::Ioc),
               out);

        REQUIRE(out.size() == 6);

        const auto& cancelledEvent{eventAt<events::CancelledEvent>(out, 5)};
        CHECK(cancelledEvent.cancelledQuantity == types::Quantity{5});
        CHECK(cancelledEvent.reason == types::CancelReason::IocRemainder);
        CHECK(rb.bestBid() == std::nullopt);
    }

    SECTION("doesn't cross") {
        types::Price sellPrice{105};

        // add gfd order
        rb.add(makeOrder(types::Side::Sell, sellPrice, {1}, {2}, {5}), out);
        out.clear();
        // add ioc order
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {10},
                         types::TimeInForce::Ioc),
               out);

        REQUIRE(out.size() == 2);

        eventAt<events::AcceptedEvent>(out, 0);
        const auto& cancelledEvent{eventAt<events::CancelledEvent>(out, 1)};
        CHECK(cancelledEvent.cancelledQuantity == types::Quantity{10});
        CHECK(rb.levelTotal(types::Side::Sell, sellPrice) == 5);
    }

    SECTION("cancelled ioc order's Id can be reused") {
        types::Price sellPrice{105};

        // add gfd order
        rb.add(makeOrder(types::Side::Sell, sellPrice, {1}, {2}, {2}), out);
        // add ioc order
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {1},
                         types::TimeInForce::Ioc),
               out);

        out.clear();

        // same (clientId, clientOrderId) is accepted again; only live orders
        // count as duplicates
        rb.add(makeOrder(types::Side::Buy, sellPrice, {2}, {3}, {1},
                         types::TimeInForce::Ioc),
               out);

        CHECK(eventAt<events::AcceptedEvent>(out, 0).orderId ==
              types::OrderId{3});

        CHECK(rb.levelTotal(types::Side::Sell, sellPrice) == 1);
    }
}

TEST_CASE("engine::reference_book cancel orders", "[reference_book]") {
    const types::Price price{100};

    book::ReferenceBook rb{};
    std::vector<events::Event> out;

    SECTION("only order at a price") {
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {10}), out);
        out.clear();
        rb.cancel(cancelOrder({1}, {2}), out);

        REQUIRE(out.size() == 2);

        const auto& cancelledEvent{eventAt<events::CancelledEvent>(out, 0)};
        CHECK(cancelledEvent.orderId == types::OrderId{1});
        CHECK(cancelledEvent.clientId == types::ClientId{1});
        CHECK(cancelledEvent.clientOrderId == types::ClientOrderId{2});
        CHECK(cancelledEvent.cancelledQuantity == types::Quantity{10});
        CHECK(cancelledEvent.reason == types::CancelReason::UserRequest);

        const auto& levelUpdate{eventAt<events::LevelUpdateEvent>(out, 1)};
        CHECK(levelUpdate.total == 0);

        CHECK(rb.bestBid() == std::nullopt);
    }

    SECTION("cancel middle of 3 orders at one price") {
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);
        rb.add(makeOrder(types::Side::Sell, price, {2}, {3}, {1}), out);
        rb.add(makeOrder(types::Side::Sell, price, {3}, {4}, {1}), out);

        REQUIRE(rb.levelTotal(types::Side::Sell, price) == 3);

        // clear 2nd (middle) order
        rb.cancel(cancelOrder({2}, {3}), out);

        REQUIRE(rb.levelTotal(types::Side::Sell, price) == 2);

        out.clear();

        // fill orders
        rb.add(makeOrder(types::Side::Buy, price, {4}, {5}, {2}), out);
        const auto& fillEventFirst{eventAt<events::FillEvent>(out, 2)};
        const auto& fillEventLast{eventAt<events::FillEvent>(out, 6)};

        CHECK(fillEventFirst.clientId == types::ClientId{1});
        CHECK(fillEventFirst.clientOrderId == types::ClientOrderId{2});

        CHECK(fillEventLast.clientId == types::ClientId{3});
        CHECK(fillEventLast.clientOrderId == types::ClientOrderId{4});
    }

    SECTION("partly filled order") {
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {3}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {2}), out);
        out.clear();

        // cancels order; expect open amount is 1
        rb.cancel(cancelOrder({1}, {2}), out);

        REQUIRE(out.size() == 2);

        const auto& cancelledEvent{eventAt<events::CancelledEvent>(out, 0)};
        CHECK(cancelledEvent.cancelledQuantity == types::Quantity{1});
    }

    SECTION("unknown order") {
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);
        out.clear();
        // invalid clientId/clientOrderId
        rb.cancel(cancelOrder({2}, {3}), out);

        REQUIRE(out.size() == 1);

        const auto& cancelRejected{
            eventAt<events::CancelRejectedEvent>(out, 0)};
        CHECK(cancelRejected.reason == types::RejectReason::UnknownOrder);
    }

    SECTION("finished orders are rejected") {
        // cancel twice
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        rb.cancel(cancelOrder({1}, {2}), out);
        out.clear();
        rb.cancel(cancelOrder({1}, {2}), out);

        REQUIRE(out.size() == 1);
        const auto& cancelRejectedTwice{
            eventAt<events::CancelRejectedEvent>(out, 0)};
        CHECK(cancelRejectedTwice.reason == types::RejectReason::UnknownOrder);

        // filled orders
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Sell, price, {2}, {3}, {5}), out);
        out.clear();
        rb.cancel(cancelOrder({1}, {2}), out);

        REQUIRE(out.size() == 1);
        const auto& cancelRejectedFilled{
            eventAt<events::CancelRejectedEvent>(out, 0)};
        CHECK(cancelRejectedFilled.reason == types::RejectReason::UnknownOrder);
    }

    SECTION("wrong client cannot cancel order") {
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {1}), out);
        out.clear();
        // different clientId, same clientOrderId; expect reject
        rb.cancel(cancelOrder({3}, {2}), out);

        REQUIRE(out.size() == 1);
        CHECK(rb.levelTotal(types::Side::Sell, price) == 1);

        const auto& cancelRejected{
            eventAt<events::CancelRejectedEvent>(out, 0)};
        CHECK(cancelRejected.reason == types::RejectReason::UnknownOrder);
    }

    SECTION("cancelled order's Id can be reused") {
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {1}), out);
        rb.cancel(cancelOrder({1}, {2}), out);
        out.clear();

        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {1}), out);

        REQUIRE(out.size() == 2);
        REQUIRE(rb.bestBid().has_value());
        CHECK(*rb.bestBid() == price);
    }
}

TEST_CASE("engine::reference_book modify orders", "[reference_book]") {
    const types::Price price{100};

    book::ReferenceBook rb{};
    std::vector<events::Event> out;

    SECTION("quantity down; priority kept") {
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {5}), out);
        out.clear();
        rb.modify(modifyOrder(price, {1}, {2}, {2}, types::Side::Buy), out);

        // Replaced, LevelUpdate
        REQUIRE(out.size() == 2);

        const auto& replaced{eventAt<events::ReplacedEvent>(out, 0)};
        CHECK(replaced.orderId == types::OrderId{1});
        CHECK(replaced.clientId == types::ClientId{1});
        CHECK(replaced.clientOrderId == types::ClientOrderId{2});
        CHECK(replaced.newPrice == price);
        CHECK(replaced.newQuantity == types::Quantity{2});
        CHECK(replaced.priorityKept == true);

        const auto& levelUpdate{eventAt<events::LevelUpdateEvent>(out, 1)};
        CHECK(levelUpdate.side == types::Side::Buy);
        CHECK(levelUpdate.price == price);
        CHECK(levelUpdate.total == 7);

        out.clear();

        // the modified order is still first in the queue, so it fills first
        rb.add(makeOrder(types::Side::Sell, price, {3}, {4}, {2}), out);

        REQUIRE(out.size() == 5);
        const auto& restingFill{eventAt<events::FillEvent>(out, 2)};
        CHECK(restingFill.clientId == types::ClientId{1});
        CHECK(restingFill.clientOrderId == types::ClientOrderId{2});
        CHECK(restingFill.leavesQuantity == types::Quantity{0});
    }

    SECTION("quantity up; priority lost") {
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {5}), out);
        out.clear();
        rb.modify(modifyOrder(price, {1}, {2}, {7}, types::Side::Buy), out);

        // Replaced, LevelUpdate (removed), LevelUpdate (rests again)
        REQUIRE(out.size() == 3);
        CHECK(eventAt<events::ReplacedEvent>(out, 0).priorityKept == false);
        CHECK(eventAt<events::LevelUpdateEvent>(out, 1).total == 5);
        CHECK(eventAt<events::LevelUpdateEvent>(out, 2).total == 12);

        out.clear();

        // the modified order moved to the back, so the 2nd order fills first
        rb.add(makeOrder(types::Side::Sell, price, {3}, {4}, {5}), out);

        REQUIRE(out.size() == 5);
        const auto& restingFill{eventAt<events::FillEvent>(out, 2)};
        CHECK(restingFill.clientId == types::ClientId{2});
        CHECK(restingFill.clientOrderId == types::ClientOrderId{3});
    }

    SECTION("price changed; priority lost") {
        const types::Price changedPrice{105};

        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {5}), out);
        // already resting at the new price, so it is ahead of the modified
        // order
        rb.add(makeOrder(types::Side::Buy, changedPrice, {3}, {4}, {4}), out);
        out.clear();

        rb.modify(modifyOrder(changedPrice, {1}, {2}, {7}, types::Side::Buy),
                  out);

        // Replaced, LevelUpdate (old level), LevelUpdate (new level)
        REQUIRE(out.size() == 3);

        const auto& replaced{eventAt<events::ReplacedEvent>(out, 0)};
        CHECK(replaced.orderId == types::OrderId{1});
        CHECK(replaced.newPrice == changedPrice);
        CHECK(replaced.newQuantity == types::Quantity{7});
        CHECK(replaced.priorityKept == false);

        const auto& oldLevel{eventAt<events::LevelUpdateEvent>(out, 1)};
        CHECK(oldLevel.price == price);
        CHECK(oldLevel.total == 5);

        const auto& newLevel{eventAt<events::LevelUpdateEvent>(out, 2)};
        CHECK(newLevel.price == changedPrice);
        CHECK(newLevel.total == 11);

        out.clear();

        // the order that was already at 105 fills first
        rb.add(makeOrder(types::Side::Sell, changedPrice, {4}, {5}, {4}), out);

        REQUIRE(out.size() == 5);
        const auto& restingFill{eventAt<events::FillEvent>(out, 2)};
        CHECK(restingFill.clientId == types::ClientId{3});
        CHECK(restingFill.clientOrderId == types::ClientOrderId{4});
    }

    SECTION("crosses, fully filled") {
        const types::Price restingPrice{90};
        const types::Price crossingPrice{105};

        // sell at 100 (order id 1), buy at 90 (order id 2)
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, restingPrice, {2}, {3}, {5}), out);
        out.clear();
        rb.modify(modifyOrder(crossingPrice, {2}, {3}, {5}, types::Side::Buy),
                  out);

        // Replaced, LevelUpdate (buy, 0), Fill, Fill, Trade,
        // LevelUpdate (sell, 0)
        REQUIRE(out.size() == 6);
        CHECK(eventAt<events::ReplacedEvent>(out, 0).priorityKept == false);

        // trades at the resting sell's price, and the modified order keeps its
        // engine order id
        const auto& trade{eventAt<events::TradeEvent>(out, 4)};
        CHECK(trade.price == price);
        CHECK(trade.quantity == types::Quantity{5});
        CHECK(trade.restingOrderId == types::OrderId{1});
        CHECK(trade.aggressorOrderId == types::OrderId{2});
        CHECK(trade.aggressorSide == types::Side::Buy);

        // both orders are gone: the book is empty
        CHECK(rb.bestBid() == std::nullopt);
        CHECK(rb.bestAsk() == std::nullopt);
    }

    SECTION("crosses, partly filled") {
        const types::Price restingPrice{90};

        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, restingPrice, {2}, {3}, {3}), out);
        out.clear();
        // buy of 8 against a sell of 5: 3 left over
        rb.modify(modifyOrder(price, {2}, {3}, {8}, types::Side::Buy), out);

        // Replaced, LevelUpdate (buy 90, 0), Fill, Fill, Trade,
        // LevelUpdate (sell, 0), LevelUpdate (buy 100, 3)
        REQUIRE(out.size() == 7);
        CHECK(eventAt<events::ReplacedEvent>(out, 0).priorityKept == false);

        const auto& aggressorFill{eventAt<events::FillEvent>(out, 2)};
        CHECK(aggressorFill.orderId == types::OrderId{2});
        CHECK(aggressorFill.fillQuantity == types::Quantity{5});
        CHECK(aggressorFill.leavesQuantity == types::Quantity{3});

        const auto& leftover{eventAt<events::LevelUpdateEvent>(out, 6)};
        CHECK(leftover.side == types::Side::Buy);
        CHECK(leftover.price == price);
        CHECK(leftover.total == 3);

        CHECK(rb.bestBid() == price);
        CHECK(rb.bestAsk() == std::nullopt);
        CHECK(rb.levelTotal(types::Side::Buy, restingPrice) == 0);
    }

    SECTION("same price and quantity") {
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        out.clear();
        rb.modify(modifyOrder(price, {1}, {2}, {5}, types::Side::Buy), out);

        // the book did not change, so there is no LevelUpdate
        REQUIRE(out.size() == 1);
        CHECK(eventAt<events::ReplacedEvent>(out, 0).priorityKept == true);
        CHECK(rb.levelTotal(types::Side::Buy, price) == 5);
    }

    SECTION("after partial fill") {
        // sell of 10 with 4 filled: 6 open
        rb.add(makeOrder(types::Side::Sell, price, {1}, {2}, {10}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {4}), out);
        out.clear();

        // 8 is above the open 6 but below the original 10. Priority is lost
        // only if the comparison uses the open quantity.
        rb.modify(modifyOrder(price, {1}, {2}, {8}, types::Side::Sell), out);

        // Replaced, LevelUpdate (removed), LevelUpdate (rests again)
        REQUIRE(out.size() == 3);
        CHECK(eventAt<events::ReplacedEvent>(out, 0).priorityKept == false);

        // the new quantity is the new open quantity; the 4 already filled are
        // not subtracted from it
        CHECK(rb.levelTotal(types::Side::Sell, price) == 8);
    }

    SECTION("rejects") {
        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        out.clear();

        // both requests use a different price and quantity from the resting
        // order, so a modify applied by mistake would change the book

        // unknown order
        rb.modify(modifyOrder({99}, {2}, {3}, {4}, types::Side::Buy), out);

        REQUIRE(out.size() == 1);
        const auto& unknownOrder{eventAt<events::ModifyRejectedEvent>(out, 0)};
        CHECK(unknownOrder.clientId == types::ClientId{2});
        CHECK(unknownOrder.clientOrderId == types::ClientOrderId{3});
        CHECK(unknownOrder.reason == types::RejectReason::UnknownOrder);

        out.clear();

        // side does not match the resting order
        rb.modify(modifyOrder({99}, {1}, {2}, {4}, types::Side::Sell), out);

        REQUIRE(out.size() == 1);
        const auto& invalidSide{eventAt<events::ModifyRejectedEvent>(out, 0)};
        CHECK(invalidSide.clientId == types::ClientId{1});
        CHECK(invalidSide.clientOrderId == types::ClientOrderId{2});
        CHECK(invalidSide.reason == types::RejectReason::InvalidSide);

        // the original order is unchanged
        CHECK(rb.bestBid() == price);
        CHECK(rb.bestAsk() == std::nullopt);
        CHECK(rb.levelTotal(types::Side::Buy, price) == 5);
    }

    SECTION("order still cancellable after priority-lost modify") {
        const types::Price changedPrice{105};

        rb.add(makeOrder(types::Side::Buy, price, {1}, {2}, {5}), out);
        rb.add(makeOrder(types::Side::Buy, price, {2}, {3}, {5}), out);
        rb.modify(modifyOrder(changedPrice, {1}, {2}, {7}, types::Side::Buy),
                  out);

        out.clear();

        rb.cancel(cancelOrder({1}, {2}), out);

        REQUIRE(out.size() == 2);

        const auto& cancelledEvent{eventAt<events::CancelledEvent>(out, 0)};
        CHECK(cancelledEvent.orderId == types::OrderId{1});
        CHECK(cancelledEvent.cancelledQuantity == types::Quantity{7});
        CHECK(cancelledEvent.reason == types::CancelReason::UserRequest);

        // only the modified order is gone
        CHECK(rb.levelTotal(types::Side::Buy, changedPrice) == 0);
        CHECK(rb.levelTotal(types::Side::Buy, price) == 5);
    }
}
