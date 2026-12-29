#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace bilog {

class Level {
  std::uint8_t val_;
  constexpr explicit Level(std::uint8_t val) noexcept : val_(val) {
  }

  static constexpr std::string_view levels[] = {"TRACE",  //
                                                "DEBUG",
                                                "INFO",
                                                "WARN",
                                                "ERROR",
                                                "FATAL"};

 public:
  // Class invariant: val_ is always in [0, size(levels)), so the array index
  // is always valid — no optional needed.
  constexpr std::string_view to_str() const {
    return levels  // NOLINT(cppcoreguidelines-pro-bounds-constant-array-index)
        [val_];
  }

  constexpr std::byte to_byte() const {
    return std::byte{val_};
  }

  constexpr friend auto operator<=>(Level lhs, Level rhs) {
    return lhs.val_ <=> rhs.val_;
  }

  constexpr friend bool operator==(Level lhs, Level rhs) = default;

  static std::optional<Level> from_byte(std::byte val) {
    if (val <= kFatal.to_byte()) {
      return Level(std::to_integer<std::uint8_t>(val));
    }
    return std::nullopt;
  }

  static const Level kTrace;
  static const Level kDebug;
  static const Level kInfo;
  static const Level kWarn;
  static const Level kError;
  static const Level kFatal;
};

inline constexpr Level Level::kTrace(0);
inline constexpr Level Level::kDebug(1);
inline constexpr Level Level::kInfo(2);
inline constexpr Level Level::kWarn(3);
inline constexpr Level Level::kError(4);
inline constexpr Level Level::kFatal(5);

}  // namespace bilog
