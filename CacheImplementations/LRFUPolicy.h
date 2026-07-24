#pragma once

#include <format>

#include "cache_interface.h"
#include "LRUPolicy.h"
#include "LFUPolicy.h"

template<typename K>
class LRFUPolicy : public KeyReplacementPolicy<K> {
  LRUPolicy<K> lru_cache_;
  LFUPolicy<K> lfu_cache_;
 public:

  explicit LRFUPolicy(size_t size) : lru_cache_(size / 2),
                                     lfu_cache_(size - (size / 2)) {
    if (size < 2) {
      throw std::runtime_error{
          std::format("Too small size ({}) for LRFU cache", size)};
    }
    lfu_cache_.SetEvictCallback([this](const K& key) {
      lru_cache_.Touch(key);
    });
    lru_cache_.SetEvictCallback([this](const K& key) {
      this->evict_callback_(key);
    });
  }

  void Touch(const K& key) override {
    if (lfu_cache_.Contains(key)) {
      lfu_cache_.Touch(key);
    } else if (lru_cache_.Contains(key)) {
      lru_cache_.Erase(key);
      lfu_cache_.Touch(key);
    } else {
      lru_cache_.Touch(key);
    }
  }

  bool Contains(const K& key) const override {
    return lru_cache_.Contains(key) || lfu_cache_.Contains(key);
  }

  void Resize(size_t new_size) override {
    if (new_size < 2) {
      throw std::runtime_error{
          std::format("Too small size ({}) for LRFU cache", new_size)};
    }
    size_t lru_size = new_size / 2;
    size_t lfu_size = new_size - lru_size;
    lru_cache_.Resize(lru_size);
    lfu_cache_.Resize(lfu_size);
  }
};