#pragma once

#include <compare> // IWYU pragma: keep
#include <cstdint>
#include <engine/book/events.hpp>
#include <engine/types.hpp>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <vector>

namespace engine::book {

struct RestingOrder {
    types::Price price{};
    types::ClientOrderId clientOrderId{};
    types::OrderId orderId{};
    types::ClientId clientId{};
    types::Quantity openQuantity{};
    types::Side side{};
};

static_assert(sizeof(RestingOrder) == 40);

struct Level {
    std::list<RestingOrder> restingOrders;
    std::uint64_t total{};
};

struct OrderKey {
    types::ClientOrderId clientOrderId{};
    types::ClientId clientId{};

    auto operator<=>(const OrderKey&) const = default;
};

struct Locator {
    types::Price price{};
    std::list<RestingOrder>::iterator iter;
    types::Side side{};
};

class ReferenceBook {
private:
    std::map<types::Price, Level, std::greater<>> bids_;
    std::map<types::Price, Level, std::less<>> asks_;
    std::map<OrderKey, Locator> index_;
    types::OrderId nextOrderId_{1};

    template <typename TLevels>
    types::Quantity
    matchAgainst(TLevels& levels, const events::NewOrderCommand& command,
                 types::OrderId aggressorId, std::vector<events::Event>& out);

    template <typename TLevels>
    void removeOrder(TLevels& levels, const Locator& locator,
                     std::vector<events::Event>& out);

    void restOrder(const events::NewOrderCommand& command,
                   const types::OrderId orderId,
                   const types::Quantity remaining,
                   std::vector<events::Event>& out);

    // for debug builds only
    void checkInvariants() const;

public:
    ReferenceBook() = default;

    // copy
    ReferenceBook(const ReferenceBook& other) = delete;
    ReferenceBook& operator=(const ReferenceBook& other) = delete;

    // move
    ReferenceBook(ReferenceBook&& other) = default;
    ReferenceBook& operator=(ReferenceBook&& other) = default;

    void add(const events::NewOrderCommand& command,
             std::vector<events::Event>& out);

    void modify(const events::ModifyOrderCommand& command,
                std::vector<events::Event>& out);

    void cancel(const events::CancelOrderCommand& command,
                std::vector<events::Event>& out);

    [[nodiscard]] std::optional<types::Price> bestBid() const;
    [[nodiscard]] std::optional<types::Price> bestAsk() const;
    [[nodiscard]] std::uint64_t levelTotal(types::Side side,
                                           types::Price price) const;
};

} // namespace engine::book