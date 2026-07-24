#pragma once

#include <cassert>
#include <format>
#include <list>
#include <stdexcept>
#include <unordered_map>

#include "cache_interface.h"

template<typename K>
class LRUPolicy : public KeyReplacementPolicy<K> {
 private:
  std::unordered_map<K, typename std::list<K>::iterator> keys_positions_;
  std::list<K> sorted_keys_;
  size_t max_size_{0};

  void EvictMostRecentlyUsed() {
    K erasing_key = sorted_keys_.back();
    sorted_keys_.pop_back();
    keys_positions_.erase(erasing_key);
    this->evict_callback_(erasing_key);
  }

  void PruneKeys() {
    while (sorted_keys_.size() > max_size_) {
      EvictMostRecentlyUsed();
    }
  }

 public:
  explicit LRUPolicy(size_t size) : max_size_(size) {
    if (size == 0) {
      throw std::runtime_error{"Zero size for LRU cache is invalid"};
    }
  }

  void Touch(const K& key) override {
    if (auto it = keys_positions_.find(key); it != keys_positions_.end()) {
      sorted_keys_.splice(sorted_keys_.begin(),
                          sorted_keys_,
                          it->second); // move to front
      return;
    }

    sorted_keys_.push_front(key);
    keys_positions_[key] = sorted_keys_.begin();
    PruneKeys();
  }

  bool Contains(const K& key) const override {
    return keys_positions_.contains(key);
  }

  void Resize(size_t new_size) override {
    if (new_size == 0) {
      throw std::runtime_error{"Zero new_size for LRU cache is invalid"};
    }
    max_size_ = new_size;
    PruneKeys();
  }

  size_t Size() const {
    return sorted_keys_.size();
  }

  bool Erase(const K& key) {
    if (auto pos_it = keys_positions_.find(key);
        pos_it != keys_positions_.end()) {
      sorted_keys_.erase(pos_it->second);
      keys_positions_.erase(pos_it);
      this->evict_callback_(key);
      return true;
    } else {
      return false;
    }
  }
};
