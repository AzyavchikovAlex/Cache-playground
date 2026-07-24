#pragma once

#include <format>

#include "cache_interface.h"
#include "LRUCache.h"
#include "LFUCache.h"

template<typename K>
class LRFUCache : public KeyReplacementPolicy<K> {
  LRUPolicy<K> lru_cache_;
  LFUCache<K> lfu_cache_;
  size_t lru_size_;
  size_t lfu_size_;
 public:

  explicit LRFUCache(size_t size) : lru_cache_(size / 2),
                                    lfu_cache_(size - (size / 2)),
                                    lru_size_(size / 2),
                                    lfu_size_(size - lru_size_) {
    if (size < 2) {
      throw std::runtime_error{
          std::format("Too small size ({}) for LRFU cache", size)};
    }
  }
  virtual ~LRFUCache() = default;

  void Touch(const K& key) override {
    if (lfu_cache_.Contains(key)) {
      lfu_cache_.Touch(key);
    } else if (lru_cache_.Contains(key)) {
      // TODO: move to lru cache
      lru_cache_.Erase(key);
      // auto erased_key = lfu_cache_.EvictKey();
      assert(!lfu_cache_.Contains(key) && !lru_cache_.Contains(erased_key));
      lfu_cache_.Touch(key);
      // lru_cache_.Touch(erased_key);
      // assert(lfu_cache_.Contains(key) && lru_cache_.Contains(erased_key));
    } else {
      lru_cache_.Touch(key);
    }
  }

  bool Contains(const K& key) const override {
    return lru_cache_.Contains(key) || lfu_cache_.Contains(key);
  }

  void Resize(size_t new_size) override {
    if (new_size != lru_size_ + lfu_size_) {
      throw std::runtime_error{"Not implemented"};
    }
  }
};