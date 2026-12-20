#pragma once

#include <cstddef>
#include <cstdint>
#include <engine/book/events.hpp>
#include <engine/types.hpp>
#include <vector>

namespace engine::protocol {
namespace events = book::events;

class OutputEncoder {
private:
    types::InstrumentId instrumentId_;
    std::uint64_t nextSequence_{1};

public:
    explicit OutputEncoder(types::InstrumentId instrumentId);

    void encode(const events::Event& event, std::vector<std::byte>& outReports,
                std::vector<std::byte>& outMarket);
};
} // namespace engine::protocol