#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "bilog/codec/binary.hpp"
#include "bilog/event.hpp"
#include "bilog/sink/file.hpp"

#ifndef BILOG_ENCODER
#define BILOG_ENCODER BinaryEncoder
#endif
#ifndef BILOG_SINK
#define BILOG_SINK FileSink
#endif

namespace bilog {

/// @brief global static logger class
template <typename EncoderT, typename SinkT>
class Logger {
  static thread_local Buffer<SinkT> buff_;

  EncoderT encoder_;
  SinkT sink_;
  Level min_level_ = Level::kError;

 public:
  using encoder_t = EncoderT;
  using sink_t = SinkT;

  Logger() = default;
  ~Logger() = default;

  Logger(Level min_level, EncoderT&& encoder, SinkT&& sink) :
      min_level_(min_level),  //
      encoder_(std::move(encoder)),
      sink_(std::move(sink)) {
  }

  Logger& operator=(Logger&& other) noexcept = default;

 private:
  static Logger& instance() {
    static Logger logger;
    return logger;
  }

  Event<EncoderT, SinkT> log(std::span<const std::uint64_t> ids) {
    buff_.set_sink(&sink_);
    return Event<EncoderT, SinkT>(min_level_, encoder_, buff_, sink_, ids);
  }

  friend void init(Level min_level, EncoderT&& encoder, SinkT&& sink);
  template <std::uint64_t... Ids>
  friend Event<EncoderT, SinkT> log();
};

template <typename EncoderT, typename SinkT>
thread_local Buffer<SinkT> Logger<EncoderT, SinkT>::buff_(SinkT::kBuffCap);

using CurrentLogger = Logger<BILOG_ENCODER, BILOG_SINK>;

inline void init(Level min_level,
                 CurrentLogger::encoder_t&& encoder,
                 CurrentLogger::sink_t&& sink) {

  auto& logger = CurrentLogger::instance();
  logger.min_level_ = min_level;

  // NOLINTNEXTLINE(performance-move-const-arg): encoder_t may not be trivially copyable
  logger.encoder_ = std::move(encoder);
  logger.sink_ = std::move(sink);
}

/// The IDs are written by preproc, leave them empty.
template <std::uint64_t... Ids>
Event<CurrentLogger::encoder_t, CurrentLogger::sink_t> log() {
  static constexpr std::array<std::uint64_t, sizeof...(Ids)> kIds{Ids...};
  return CurrentLogger::instance().log(kIds);
}

};  // namespace bilog
