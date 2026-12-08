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

// builds GFD order
events::NewOrderCommand makeOrder(types::Side side, types::Price price,
                                  types::ClientId clientId,
                                  types::ClientOrderId clientOrderId,
                                  types::Quantity quantity) {
    return {.price = price,
            .clientOrderId = clientOrderId,
            .clientId = clientId,
            .quantity = quantity,
            .side = side,
            .tif = types::TimeInForce::Gfd};
}

template <typename T>
const T& eventAt(const std::vector<events::Event>& out, std::size_t index) {
    REQUIRE(index < out.size());
    REQUIRE(std::holds_alternative<T>(out[index]));
    return std::get<T>(out[index]);
}

} // namespace

TEST_CASE("engine::reference_book add resting orders", "[reference_book]") {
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
