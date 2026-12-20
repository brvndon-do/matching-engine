// TODO: maybe move this file under src/protocol; update CMakeLists.txt

#include <engine/book/events.hpp>
#include <engine/protocol/outbound_market_data.hpp>
#include <engine/protocol/outbound_reports.hpp>
#include <engine/protocol/output_encoder.hpp>
#include <engine/types.hpp>
#include <span>
#include <type_traits>
#include <variant>

namespace engine::protocol {
namespace reports = protocol::outbound::reports;
namespace market_data = protocol::outbound::market_data;

namespace {
reports::Accepted toWire(const events::AcceptedEvent& e) {
    return {.clientOrderId = e.clientOrderId,
            .orderId = e.orderId,
            .price = e.price,
            .clientId = e.clientId,
            .quantity = e.quantity,
            .side = e.side};
}

reports::Fill toWire(const events::FillEvent& e) {
    return {.fillPrice = e.price,
            .clientOrderId = e.clientOrderId,
            .orderId = e.orderId,
            .clientId = e.clientId,
            .fillQuantity = e.fillQuantity,
            .leavesQuantity = e.leavesQuantity,
            .isAggressor = e.isAggressor};
}

reports::Cancelled toWire(const events::CancelledEvent& e) {
    return {.clientOrderId = e.clientOrderId,
            .orderId = e.orderId,
            .clientId = e.clientId,
            .cancelledQuantity = e.cancelledQuantity,
            .reason = e.reason};
}

reports::Replaced toWire(const events::ReplacedEvent& e) {
    return {.clientOrderId = e.clientOrderId,
            .orderId = e.orderId,
            .newPrice = e.newPrice,
            .clientId = e.clientId,
            .newQuantity = e.newQuantity,
            .priorityKept = e.priorityKept};
}

// TODO: template this shit?
reports::Rejected toWire(const events::RejectedEvent& e) {
    return {.clientOrderId = e.clientOrderId,
            .clientId = e.clientId,
            .reason = e.reason};
}

reports::CancelReject toWire(const events::CancelRejectedEvent& e) {
    return {.clientOrderId = e.clientOrderId,
            .clientId = e.clientId,
            .reason = e.reason};
}

reports::ModifyReject toWire(const events::ModifyRejectedEvent& e) {
    return {.clientOrderId = e.clientOrderId,
            .clientId = e.clientId,
            .reason = e.reason};
}

market_data::Trade toWire(const events::TradeEvent& e) {
    return {.price = e.price,
            .restingOrderId = e.restingOrderId,
            .aggressorOrderId = e.aggressorOrderId,
            .quantity = e.quantity,
            .aggressorSide = e.aggressorSide};
}

market_data::LevelUpdate toWire(const events::LevelUpdateEvent& e) {
    return {.price = e.price, .totalQuantity = e.total, .side = e.side};
}

} // namespace

OutputEncoder::OutputEncoder(types::InstrumentId instrumentId)
    : instrumentId_{instrumentId} {}

void OutputEncoder::encode(const events::Event& event,
                           std::vector<std::byte>& outReports,
                           std::vector<std::byte>& outMarket) {
    std::visit(
        [&](const auto& e) {
            auto msg{toWire(e)};
            msg.header.instrumentId = instrumentId_.value;
            msg.header.sequence = nextSequence_++;

            using TagEnum = decltype(msg.header.type);
            auto& out{std::is_same_v<TagEnum, types::OutboundReportsMessageType>
                          ? outReports
                          : outMarket};

            const auto bytes{std::as_bytes(std::span{&msg, 1})};
            out.insert(out.end(), bytes.begin(), bytes.end());
        },
        event);
}
} // namespace engine::protocol