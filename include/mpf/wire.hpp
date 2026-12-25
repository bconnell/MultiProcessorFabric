#pragma once

#include "mpf/fabric.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace mpf {
// Experimental MPF v1 message representation. Not a PCIe/CXL protocol.
inline constexpr std::size_t wire_size = 24;
using Frame = std::array<std::uint8_t, wire_size>;
[[nodiscard]] std::optional<Frame> encode(const Message& message) noexcept;
[[nodiscard]] std::optional<Message> decode(std::span<const std::uint8_t> frame) noexcept;
} // namespace mpf
