#include <array>
#include <bit>
#include <catch2/catch_template_test_macros.hpp>
#include <cstdint>
#include <engine/protocol/inbound.hpp>
#include <engine/protocol/outbound_market_data.hpp>
#include <engine/protocol/outbound_reports.hpp>
#include <numeric>

namespace inbound = engine::protocol::inbound;
namespace outbound_market_data = engine::protocol::outbound::market_data;
namespace outbound_reports = engine::protocol::outbound::reports;

template <typename T> void checkRoundTrip() {
    std::array<std::uint8_t, sizeof(T)> in{};
    std::ranges::iota(in, std::uint8_t{1});

    auto msg{std::bit_cast<T>(in)};
    auto out{std::bit_cast<decltype(in)>(msg)};

    REQUIRE(out == in);
}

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