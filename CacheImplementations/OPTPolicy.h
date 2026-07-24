#pragma once

#include <algorithm>
#include <cassert>
#include <format>
#include <list>
#include <stdexcept>
#include <unordered_map>
#include <set>

#include "cache_interface.h"

// offline algo, that requires future knowledge in constructor
template<typename K>
class OPTPolicy : public KeyReplacementPolicy<K> {
 private:
  std::unordered_map<K, std::vector<int64_t>> future_accesses_;
  struct KeyInfo {
    int64_t next_access;
    K key;

    auto operator<=>(const KeyInfo&) const = default;
  };
  std::unordered_map<K, typename std::set<KeyInfo>::iterator> keys_info_;
  std::set<KeyInfo, std::greater<KeyInfo>> cache_;
  size_t max_size_{0};

 private:

  void PruneCache() {
    if (cache_.size() >= max_size_) {
      K erasing_key = cache_.begin()->key;
      keys_info_.erase(erasing_key);
      cache_.erase(cache_.begin());
      this->evict_callback_(erasing_key);
    }
  }

  void TouchInternal(const K& key) {
    auto times_it = future_accesses_.find(key);
    if (times_it == future_accesses_.end() || times_it->second.size() < 2) {
      throw std::runtime_error{"Invalid future provided in constructor"};
    }
    auto& times = times_it->second;
    times.pop_back();
    int64_t next_access = times.back();

    // erase from cache if present
    if (auto it = keys_info_.find(key); it != keys_info_.end()) {
      assert(it->second != cache_.end());
      cache_.erase(it->second);
    }

    // do nothing if the object has not been accessed for a long time
    if (cache_.size() == max_size_
        && next_access >= cache_.begin()->next_access) {
      keys_info_.erase(key);
      this->evict_callback_(key);
      return;
    }

    // prune cache
    PruneCache();

    // insert
    auto [cache_it, inserted] = cache_.insert(KeyInfo{
        .next_access = next_access,
        .key = key,
    });
    assert(inserted);
    keys_info_[key] = cache_it;
  }

 public:
  explicit OPTPolicy(size_t size,
                     const auto key_sequence_begin,
                     const auto key_sequence_end)
      : max_size_(size) {
    if (size == 0) {
      throw std::runtime_error{"Zero size for OPT cache is invalid"};
    }
    int64_t time = 0;
    for (auto it = key_sequence_begin; it != key_sequence_end; ++it) {
      static_assert(std::is_same_v<K, std::remove_cvref_t<decltype(*it)>>,
                    "Iterator must point to the same type as T");

      future_accesses_[*it].push_back(time);
      ++time;
    }

    for (auto& [key, times] : future_accesses_) {
      times.push_back(std::numeric_limits<int64_t>::max());
      std::ranges::reverse(times);
    }
  }

  // not always inserts into cache! (e.g., if the key is never touched in the future)
  void Touch(const K& key) override {
    TouchInternal(key);
  }

  bool Contains(const K& key) const override {
    return keys_info_.contains(key);
  }

  void Resize(size_t new_size) override {
    if (new_size < 1) {
      throw std::runtime_error{"Zero size for OPT cache is invalid"};
    }
    PruneCache();
  }
};
