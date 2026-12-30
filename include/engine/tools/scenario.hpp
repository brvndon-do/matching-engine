#pragma once

#include <array>
#include <cstddef>
#include <engine/protocol/inbound.hpp>
#include <engine/types.hpp>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace engine::tools::scenario {
namespace inbound = engine::protocol::inbound;

using InboundMessage =
    std::variant<inbound::NewOrder, inbound::ModifyOrder, inbound::CancelOrder,
                 inbound::SnapshotRequest>;

struct ParseError {
    std::size_t line;
    std::string message;
};

struct SymbolEntry {
    std::string_view symbol;
    types::InstrumentId id;
};

// TODO: use std::map/unordered_map if this grows big. for now, we can bake this
// into the .rodata and perform a linear scan
inline constexpr std::array kSymbols{
    SymbolEntry{.symbol = "AAA", .id = types::InstrumentId{0}},
    SymbolEntry{.symbol = "BBB", .id = types::InstrumentId{1}}};

[[nodiscard]] std::expected<std::optional<InboundMessage>, std::string>
parseLine(std::string_view line);

[[nodiscard]] std::expected<std::vector<InboundMessage>, ParseError>
parseScenario(std::string_view text);

[[nodiscard]] std::optional<types::InstrumentId>
symbolToId(std::string_view symbol);

[[nodiscard]] std::optional<std::string_view>
idToSymbol(types::InstrumentId id);
} // namespace engine::tools::scenario