#pragma once

#include <memory>
#include <variant>
#include <functional>

template<typename K>
class KeyReplacementPolicy {
 protected:
  std::function<void(const K&)> evict_callback_{[](const K&) -> void {
    return;
  }};

 public:
  using KeyType = K;

  virtual ~KeyReplacementPolicy() = default;

  void SetEvictCallback(std::function<void(const K&)> callback) {
    evict_callback_ = std::move(callback);
  }

  virtual void Touch(const K& key) = 0;
  virtual bool Contains(const K& key) const = 0;

  virtual void Resize(size_t new_size) = 0;
};


using AnyPolicy = std::variant<
    std::shared_ptr<KeyReplacementPolicy<int64_t>>,
    std::shared_ptr<KeyReplacementPolicy<std::string>>
>;
