#include <algorithm>
#include <charconv>
#include <engine/protocol/inbound.hpp>
#include <engine/tools/scenario.hpp>
#include <engine/types.hpp>
#include <expected>
#include <format>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>
#include <system_error>
#include <vector>

namespace engine::tools::scenario {

using Args = std::span<const std::string_view>;

namespace {
inline constexpr std::size_t kNewOrderArgumentSize = 7;
inline constexpr std::size_t kModifyOrderArgumentSize = 6;
inline constexpr std::size_t kCancelOrderArgumentSize = 3;
inline constexpr std::size_t kSnapshotRequestArgumentSize = 1;

template <typename TNumericContainer>
concept HasValue = requires(TNumericContainer t) { t.value; };

template <typename TNumericContainer>
    requires HasValue<TNumericContainer>
std::expected<void, std::string> parseNumeric(std::string_view s,
                                              TNumericContainer& out,
                                              std::string_view messageType) {
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), out.value);
    if (ec != std::errc{} || ptr != s.data() + s.size())
        return std::unexpected{std::format(
            "{}: failed to parse '{}' into numeric value", messageType, s)};

    return {};
}

template <typename TNumericContainer>
    requires HasValue<TNumericContainer>
std::expected<void, std::string>
parseOrderId(std::string_view s, TNumericContainer& out,
             std::string_view messageType, char prefixTag) {
    if (s[0] != prefixTag)
        return std::unexpected{
            std::format("{}: unexpected prefix tag '{}' into '{}'", messageType,
                        s[0], prefixTag)};

    if (auto numericParseResult{parseNumeric(s.substr(1), out, messageType)};
        !numericParseResult.has_value())
        return std::unexpected{numericParseResult.error()};

    return {};
}

std::expected<inbound::NewOrder, std::string> parseNew(Args args) {
    if (args.size() != kNewOrderArgumentSize)
        return std::unexpected{std::format("N: expected {} arguments, got {}",
                                           kNewOrderArgumentSize, args.size())};

    auto symbolParseResult{symbolToId(args[0])};
    if (!symbolParseResult.has_value())
        return std::unexpected{
            std::format("N: failed to parse symbol '{}'", args[0])};

    types::Side side{args[1] == "B" ? types::Side::Buy : types::Side::Sell};
    types::TimeInForce tif{args[2] == "GFD" ? types::TimeInForce::Gfd
                                            : types::TimeInForce::Ioc};
    types::Price price{};
    if (auto priceParseResult{parseNumeric(args[3], price, "N")};
        !priceParseResult.has_value())
        return std::unexpected{priceParseResult.error()};

    types::Quantity qty{};
    if (auto qtyParseResult{parseNumeric(args[4], qty, "N")};
        !qtyParseResult.has_value())
        return std::unexpected{qtyParseResult.error()};

    types::ClientId clientId{};
    if (auto clientIdParseResult{parseOrderId(args[5], clientId, "N", 'c')};
        !clientIdParseResult.has_value())
        return std::unexpected{clientIdParseResult.error()};

    types::ClientOrderId orderId{};
    if (auto orderIdResult{parseOrderId(args[6], orderId, "N", 'o')};
        !orderIdResult.has_value())
        return std::unexpected{orderIdResult.error()};

    return inbound::NewOrder{.type = engine::types::InboundMessageType::New,
                             .side = side,
                             .tif = tif,
                             .clientId = clientId,
                             .clientOrderId = orderId,
                             .instrumentId = *symbolParseResult,
                             .quantity = qty,
                             .price = price};
}

std::expected<inbound::ModifyOrder, std::string> parseModify(Args args) {}

std::expected<inbound::CancelOrder, std::string> parseCancel(Args args) {}

std::expected<inbound::SnapshotRequest, std::string>
parseSnapshotRequest(Args args) {}
} // namespace

std::expected<std::optional<InboundMessage>, std::string>
parseLine(std::string_view line) {
    if (line.starts_with('#'))
        return std::nullopt;

    const auto tokens{
        line | std::views::split(' ') |
        std::views::filter([](auto&& t) { return !std::ranges::empty(t); }) |
        std::views::transform([](auto&& t) { return std::string_view{t}; }) |
        std::ranges::to<std::vector<std::string_view>>()};

    if (tokens.empty())
        return std::nullopt;

    const auto cmd{tokens[0]};
    if (cmd.size() != 1)
        return std::unexpected{
            std::format("expected 1 char for command, got '{}'", cmd)};

    const Args args{std::span{tokens}.subspan(1)};

    switch (cmd[0]) {
    case 'N':
        return parseNew(args);
    case 'M':
        return parseModify(args);
    case 'X':
        return parseCancel(args);
    case 'S':
        return parseSnapshotRequest(args);
    default:
        return std::unexpected{std::format("unknown command: '{}'", cmd[0])};
    }
}

std::expected<std::vector<InboundMessage>, ParseError>
parseScenario(std::string_view text);

std::optional<types::InstrumentId> symbolToId(std::string_view symbol) {
    const auto iter{std::ranges::find(kSymbols, symbol, &SymbolEntry::symbol)};
    if (iter == kSymbols.end())
        return std::nullopt;

    return iter->id;
}

std::optional<std::string_view> idToSymbol(types::InstrumentId id) {
    const auto iter{std::ranges::find(kSymbols, id, &SymbolEntry::id)};
    if (iter == kSymbols.end())
        return std::nullopt;

    return iter->symbol;
}
} // namespace engine::tools::scenario