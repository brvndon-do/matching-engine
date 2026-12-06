#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <engine/types.hpp>
#include <type_traits>

namespace engine::protocol::wire {
template <typename TStruct>
concept WireMessage = std::is_trivially_copyable_v<TStruct> &&
                      std::is_standard_layout_v<TStruct> &&
                      std::has_unique_object_representations_v<TStruct>;

// NOTE: this is deliberately ordered. type should be at byte 0, followed by
// instrumentId and then sequence!
template <typename TTagEnum>
    requires std::is_scoped_enum_v<TTagEnum> && (sizeof(TTagEnum) == 1)
struct OutboundMessageHeader {
    TTagEnum type{};
    std::byte _reserved0[3]{};
    std::uint32_t instrumentId{};
    std::uint64_t sequence{};
};

static_assert(offsetof(OutboundMessageHeader<types::OutboundReportsMessageType>,
                       type) == 0);
static_assert(offsetof(OutboundMessageHeader<types::OutboundReportsMessageType>,
                       instrumentId) == 4);
static_assert(offsetof(OutboundMessageHeader<types::OutboundReportsMessageType>,
                       sequence) == 8);

static_assert(
    offsetof(OutboundMessageHeader<types::OutboundMarketDataMessageType>,
             type) == 0);
static_assert(
    offsetof(OutboundMessageHeader<types::OutboundMarketDataMessageType>,
             instrumentId) == 4);
static_assert(
    offsetof(OutboundMessageHeader<types::OutboundMarketDataMessageType>,
             sequence) == 8);

inline constexpr std::size_t kInboundMessageSize = 32;
inline constexpr std::size_t kOutboundReportMessageSize = 64;
inline constexpr std::size_t kOutboundMarketDataMessageSize = 64;

static_assert(std::endian::native == std::endian::little);
} // namespace engine::protocol::wire