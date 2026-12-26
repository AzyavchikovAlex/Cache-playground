#pragma once

#include <cassert>
#include <format>
#include <list>
#include <stdexcept>
#include <unordered_map>

#include "cache_interface.h"
#include "util.h"

template<typename K>
class LRUPolicy : public KeyReplacementPolicy<K> {
 private:
  LinkedHashSet<K> keys;
  size_t max_size_{0};

  void PruneKeys() {
    while (keys.Size() > max_size_) {
      K evictable = keys.Back();
      keys.PopBack();
      this->evict_callback_(evictable);
    }
  }

 public:
  explicit LRUPolicy(size_t size) : max_size_(size) {
    if (size == 0) {
      throw std::runtime_error{"Zero size for LRU cache is invalid"};
    }
  }

  void Touch(const K& key) override {
    keys.PushFront(key);
    PruneKeys();
  }

  bool Contains(const K& key) const override {
    return keys.Contains(key);
  }

  void Resize(size_t new_size) override {
    if (new_size == 0) {
      throw std::runtime_error{"Zero new_size for LRU cache is invalid"};
    }
    max_size_ = new_size;
    PruneKeys();
  }

  size_t Size() const {
    return keys.Size();
  }

  bool Erase(const K& key) {
    return keys.Erase(key);
  }
};
