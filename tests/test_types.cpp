#include <catch2/catch_test_macros.hpp>
#include <engine/types.hpp>

namespace types = engine::types;

template <typename A, typename B>
concept Addable = requires(A a, B b) { a + b; };

TEST_CASE("engine::types supported/unsupported arithmetic operators",
          "[types]") {
    static_assert(!Addable<types::Price, types::Quantity>);
    static_assert(Addable<types::Quantity, types::Quantity>);
}