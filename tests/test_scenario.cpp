#include "engine/types.hpp"
#include <catch2/catch_test_macros.hpp>
#include <engine/protocol/inbound.hpp>
#include <engine/tools/scenario.hpp>
#include <variant>

namespace inbound = engine::protocol::inbound;
namespace types = engine::types;
namespace scenario = engine::tools::scenario;

namespace {
template <typename T>
const T& getMessage(const scenario::InboundMessage& message) {
    REQUIRE(std::holds_alternative<T>(message));
    return std::get<T>(message);
}
} // namespace

TEST_CASE("engine::tools::scenario parse line") {
    SECTION("parse new order") {
        auto parseResult{scenario::parseLine("N AAA B GFD 10000 10 c1 o1")};

        REQUIRE(parseResult.has_value());
        REQUIRE(parseResult->has_value());

        inbound::NewOrder order{getMessage<inbound::NewOrder>(**parseResult)};
        CHECK(order.type == types::InboundMessageType::New);
        CHECK(order.side == types::Side::Buy);
        CHECK(order.tif == types::TimeInForce::Gfd);
        CHECK(order.clientId == types::ClientId{1});
        CHECK(order.clientOrderId == types::ClientOrderId{1});
        CHECK(order.instrumentId == types::InstrumentId{0});
        CHECK(order.quantity == types::Quantity{10});
        CHECK(order.price == types::Price{10000});
    }
}