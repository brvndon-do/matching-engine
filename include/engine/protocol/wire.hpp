#pragma once

#include <cstddef>
#include <type_traits>

namespace engine::protocol::wire {
template <typename TStruct>
concept WireMessage = std::is_trivially_copyable_v<TStruct> &&
                      std::is_standard_layout_v<TStruct> &&
                      std::has_unique_object_representations_v<TStruct>;

inline constexpr std::size_t kInboundMessageSize = 32;
inline constexpr std::size_t kOutboundReportMessageSize = 64;

} // namespace engine::protocol::wire