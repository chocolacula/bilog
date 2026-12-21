#pragma once

#include <cstddef>
#include <cstring>
#include <new>

namespace bilog {

template <typename SinkT>
class Buffer {
  std::byte* data_ = nullptr;
  size_t cursor_{};
  size_t cap_{};
  SinkT* sink_ = nullptr;

  static constexpr std::align_val_t kAlign{64};

 public:
  explicit Buffer(std::size_t size) : data_(new (kAlign) std::byte[size]), cap_(size) {
  }

  // Events keep a pointer to their buffer, so it stays where it was created.

  Buffer(const Buffer&) = delete;
  Buffer& operator=(const Buffer&) = delete;
  Buffer(Buffer&&) = delete;
  Buffer& operator=(Buffer&&) = delete;

  ~Buffer() {
    if (sink_ != nullptr) {
      sink_->flush(*this);
    }
    ::operator delete[](data_, kAlign);
  }

  void set_sink(SinkT* sink) {
    sink_ = sink;
  }

  void append(std::byte b) {
    if (cursor_ >= cap_) [[unlikely]] {
      return;
    }
    append_unsafe(b);
  }

  void append_unsafe(std::byte b) {
    data_[cursor_++] = b;
  }

  void append(const std::byte* data, size_t size) {
    if (cursor_ + size > cap_) [[unlikely]] {
      append_unsafe(data, cap_ - cursor_);
      return;
    }
    append_unsafe(data, size);
  }

  void append_unsafe(const std::byte* data, size_t size) {
    std::memcpy(data_ + cursor_, data, size);
    cursor_ += size;
  }

  [[nodiscard]] const std::byte* data() const {
    return data_;
  }

  [[nodiscard]] std::size_t size() const {
    return cursor_;
  }

  void clear() {
    cursor_ = 0;
  }
};

}  // namespace bilog
