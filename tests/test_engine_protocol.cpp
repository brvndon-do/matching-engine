#include <array>
#include <bit>
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <engine/book/events.hpp>
#include <engine/protocol/inbound.hpp>
#include <engine/protocol/outbound_market_data.hpp>
#include <engine/protocol/outbound_reports.hpp>
#include <engine/protocol/output_encoder.hpp>
#include <engine/types.hpp>
#include <numeric>
#include <vector>

namespace types = engine::types;
namespace protocol = engine::protocol;
namespace inbound = protocol::inbound;
namespace outbound_market_data = protocol::outbound::market_data;
namespace outbound_reports = protocol::outbound::reports;
namespace events = engine::book::events;

namespace {
template <typename T> void checkRoundTrip() {
    std::array<std::uint8_t, sizeof(T)> in{};
    std::ranges::iota(in, std::uint8_t{1});

    auto msg{std::bit_cast<T>(in)};
    auto out{std::bit_cast<decltype(in)>(msg)};

    REQUIRE(out == in);
}

template <typename T>
T messageAt(const std::vector<std::byte>& stream, std::size_t index) {
    REQUIRE(stream.size() >= (index + 1) * sizeof(T));

    T msg{};
    std::memcpy(&msg, stream.data() + (index * sizeof(T)), sizeof(T));

    return msg;
}
} // namespace

TEMPLATE_TEST_CASE("engine::protocol encode/decode inbound messages",
                   "[protocol][inbound][template]", inbound::NewOrder,
                   inbound::ModifyOrder, inbound::CancelOrder,
                   inbound::SnapshotRequest) {
    checkRoundTrip<TestType>();
}

// TODO: this logic is the same as above; consider merging if no other cases are
// considered
TEMPLATE_TEST_CASE("engine::protocol encode/decode outbound messages",
                   "[protocol][outbound][template]", outbound_reports::Accepted,
                   outbound_reports::Fill, outbound_reports::Cancelled,
                   outbound_reports::Replaced, outbound_reports::Rejected,
                   outbound_reports::CancelReject,
                   outbound_reports::ModifyReject, outbound_market_data::Trade,
                   outbound_market_data::SnapshotEnd,
                   outbound_market_data::LevelUpdate,
                   outbound_market_data::SnapshotLevel) {
    checkRoundTrip<TestType>();
}

TEST_CASE("engine::protocol test output encoder",
          "[protocol][output_encoder]") {
    protocol::OutputEncoder encoder{types::InstrumentId{7}};
    std::vector<std::byte> outReports;
    std::vector<std::byte> outMarket;

    SECTION("event: Accepted") {
        events::AcceptedEvent e{.price = types::Price{10'050},
                                .orderId = types::OrderId{42},
                                .clientOrderId = types::ClientOrderId{1001},
                                .clientId = types::ClientId{3},
                                .quantity = types::Quantity{25},
                                .side = types::Side::Sell};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::Accepted));
        REQUIRE(outMarket.empty());

        const auto msg{messageAt<outbound_reports::Accepted>(outReports, 0)};
        CHECK(msg.header.type == types::OutboundReportsMessageType::Accepted);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.price == e.price);
        CHECK(msg.orderId == e.orderId);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.quantity == e.quantity);
        CHECK(msg.side == e.side);
    }

    SECTION("event: Rejected") {
        events::RejectedEvent e{.clientOrderId = types::ClientOrderId{423},
                                .clientId = types::ClientId{10},
                                .reason = types::RejectReason::UnknownOrder};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::Rejected));
        REQUIRE(outMarket.empty());

        const auto msg{messageAt<outbound_reports::Rejected>(outReports, 0)};
        CHECK(msg.header.type == types::OutboundReportsMessageType::Rejected);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.reason == e.reason);
    }

    SECTION("event: LevelUpdate") {
        events::LevelUpdateEvent e{.price = types::Price{10'023},
                                   .total = 97,
                                   .side = types::Side::Sell};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outMarket.size() == sizeof(outbound_market_data::LevelUpdate));
        REQUIRE(outReports.empty());

        const auto msg{
            messageAt<outbound_market_data::LevelUpdate>(outMarket, 0)};
        CHECK(msg.header.type ==
              types::OutboundMarketDataMessageType::LevelUpdate);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.price == e.price);
        CHECK(msg.totalQuantity == e.total);
        CHECK(msg.side == e.side);
    }

    SECTION("event: Fill") {
        events::FillEvent e{.price = types::Price{11'016},
                            .orderId = types::OrderId{42},
                            .clientOrderId = types::ClientOrderId{404},
                            .clientId = types::ClientId{10},
                            .fillQuantity = types::Quantity{10},
                            .leavesQuantity = types::Quantity{23},
                            .isAggressor = true};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::Fill));
        REQUIRE(outMarket.empty());

        const auto msg{messageAt<outbound_reports::Fill>(outReports, 0)};
        CHECK(msg.header.type == types::OutboundReportsMessageType::Fill);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.fillPrice == e.price);
        CHECK(msg.orderId == e.orderId);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.fillQuantity == e.fillQuantity);
        CHECK(msg.leavesQuantity == e.leavesQuantity);
        CHECK(msg.isAggressor == e.isAggressor);
    }

    SECTION("event: Trade") {
        events::TradeEvent e{.price = types::Price{12'013},
                             .restingOrderId = types::OrderId{3},
                             .aggressorOrderId = types::OrderId{18},
                             .quantity = types::Quantity{10},
                             .aggressorSide = types::Side::Sell};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outMarket.size() == sizeof(outbound_market_data::Trade));
        REQUIRE(outReports.empty());

        const auto msg{messageAt<outbound_market_data::Trade>(outMarket, 0)};
        CHECK(msg.header.type == types::OutboundMarketDataMessageType::Trade);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.price == e.price);
        CHECK(msg.restingOrderId == e.restingOrderId);
        CHECK(msg.aggressorOrderId == e.aggressorOrderId);
        CHECK(msg.quantity == e.quantity);
        CHECK(msg.aggressorSide == e.aggressorSide);
    }

    SECTION("event: Cancelled") {
        events::CancelledEvent e{.orderId = types::OrderId{1},
                                 .clientOrderId = types::ClientOrderId{100},
                                 .clientId = types::ClientId{10},
                                 .cancelledQuantity = types::Quantity{55},
                                 .reason = types::CancelReason::IocRemainder};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::Cancelled));
        REQUIRE(outMarket.empty());

        const auto msg{messageAt<outbound_reports::Cancelled>(outReports, 0)};
        CHECK(msg.header.type == types::OutboundReportsMessageType::Cancelled);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.orderId == e.orderId);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.cancelledQuantity == e.cancelledQuantity);
        CHECK(msg.reason == e.reason);
    }

    SECTION("event: CancelRejected") {
        events::CancelRejectedEvent e{.clientOrderId = types::ClientOrderId{1},
                                      .clientId = types::ClientId{2},
                                      .reason =
                                          types::RejectReason::UnknownOrder};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::CancelReject));
        REQUIRE(outMarket.empty());

        const auto msg{
            messageAt<outbound_reports::CancelReject>(outReports, 0)};
        CHECK(msg.header.type ==
              types::OutboundReportsMessageType::CancelReject);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.reason == e.reason);
    }

    SECTION("event: Replaced") {
        events::ReplacedEvent e{.newPrice = types::Price{111},
                                .orderId = types::OrderId{53},
                                .clientOrderId = types::ClientOrderId{99},
                                .clientId = types::ClientId{537},
                                .newQuantity = types::Quantity{60},
                                .priorityKept = true};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::Replaced));
        REQUIRE(outMarket.empty());

        const auto msg{messageAt<outbound_reports::Replaced>(outReports, 0)};
        CHECK(msg.header.type == types::OutboundReportsMessageType::Replaced);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.newPrice == e.newPrice);
        CHECK(msg.orderId == e.orderId);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.newQuantity == e.newQuantity);
        CHECK(msg.priorityKept == e.priorityKept);
    }

    SECTION("event: ModifyRejected") {
        events::ModifyRejectedEvent e{.clientOrderId =
                                          types::ClientOrderId{211},
                                      .clientId = types::ClientId{63},
                                      .reason = types::RejectReason::PoolFull};

        encoder.encode(e, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::ModifyReject));
        REQUIRE(outMarket.empty());

        const auto msg{
            messageAt<outbound_reports::ModifyReject>(outReports, 0)};
        CHECK(msg.header.type ==
              types::OutboundReportsMessageType::ModifyReject);
        CHECK(msg.header.instrumentId == 7);
        CHECK(msg.header.sequence == 1);
        CHECK(msg.clientOrderId == e.clientOrderId);
        CHECK(msg.clientId == e.clientId);
        CHECK(msg.reason == e.reason);
    }

    SECTION("two event sequences") {
        events::AcceptedEvent acceptedEvent{.price = types::Price{10'050},
                                            .orderId = types::OrderId{42},
                                            .clientOrderId =
                                                types::ClientOrderId{1001},
                                            .clientId = types::ClientId{3},
                                            .quantity = types::Quantity{25},
                                            .side = types::Side::Buy};

        events::LevelUpdateEvent levelUpdateEvent{.price = types::Price{10'023},
                                                  .total = 97,
                                                  .side = types::Side::Sell};

        encoder.encode(acceptedEvent, outReports, outMarket);
        encoder.encode(levelUpdateEvent, outReports, outMarket);

        REQUIRE(outReports.size() == sizeof(outbound_reports::Accepted));
        REQUIRE(outMarket.size() == sizeof(outbound_market_data::LevelUpdate));

        const auto acceptedMsg{
            messageAt<outbound_reports::Accepted>(outReports, 0)};
        const auto levelUpdateMsg{
            messageAt<outbound_market_data::LevelUpdate>(outMarket, 0)};

        CHECK(acceptedMsg.header.sequence == 1);
        CHECK(levelUpdateMsg.header.sequence == 2);
    }
}