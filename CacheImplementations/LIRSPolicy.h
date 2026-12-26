#pragma once

#include <list>
#include <queue>
#include <format>
#include <exception>
#include <cassert>
#include <unordered_map>

#include "cache_interface.h"

template<typename K>
class LIRSPolicy : public KeyReplacementPolicy<K> {
 protected:
  static constexpr size_t kMaxHistorySizeRatio{2};
  size_t max_hir_keys_count_{0};
  size_t max_lir_keys_count_{0};
  size_t lir_keys_count_{0};
  const size_t max_history_size_;
  enum class KeyState {
    LIR, // Low Inter-reference Recency
    HIR, // High Inter-reference Recency
    DELETED,
  };

  struct KeyInfo {
    KeyState state;
    std::optional<typename std::list<K>::iterator> stack_it;
    std::optional<typename std::list<K>::iterator> queue_it;
    std::optional<typename std::list<K>::iterator> deleted_queue_it;
  };

  std::unordered_map<K, KeyInfo> keys_info_;
  std::list<K> hir_queue_;
  std::list<K> lir_stack_;
  std::list<K> deleted_keys_;

 protected:
  void PruneQueue() {
    while (hir_queue_.size() > max_hir_keys_count_) {
      auto info_it = keys_info_.find(hir_queue_.back());
      auto& [key, info] = *info_it;

      info.queue_it = std::nullopt;
      info.state = KeyState::DELETED;
      hir_queue_.pop_back();

      if (!info.stack_it.has_value()) {
        keys_info_.erase(info_it);
      } else {
        deleted_keys_.push_front(key);
        info.deleted_queue_it = deleted_keys_.begin();
      }
      this->evict_callback_(key);
    }
  }

  // may insert too much values to queue
  void PruneStack() {
    // cut tail
    while (!lir_stack_.empty()) {
      auto info_it = keys_info_.find(lir_stack_.back());
      auto& [key, info] = *info_it;

      if (info.state == KeyState::LIR &&
          lir_keys_count_ <= max_lir_keys_count_) {
        break;
      }

      info.stack_it = std::nullopt;
      lir_stack_.pop_back();

      if (info.state == KeyState::LIR) {
        hir_queue_.push_front(key);
        info.queue_it = hir_queue_.begin();
        info.state = KeyState::HIR;
        --lir_keys_count_;
      } else if (info.state == KeyState::HIR) {
        assert(info.queue_it.has_value());
      } else if (info.state == KeyState::DELETED) {
        assert(info.queue_it == std::nullopt);
        assert(info.deleted_queue_it.has_value());
        deleted_keys_.erase(info.deleted_queue_it.value());
        keys_info_.erase(info_it);
      }
    }

    // remove deleted
    while (keys_info_.size() > max_history_size_) {
      assert(!deleted_keys_.empty());
      K oldest_deleted_key = deleted_keys_.back();
      deleted_keys_.pop_back();

      auto info_it = keys_info_.find(oldest_deleted_key);
      assert(info_it != keys_info_.end());
      auto& info = info_it->second;
      assert(info.queue_it == std::nullopt);
      assert(info.stack_it.has_value());
      lir_stack_.erase(info.stack_it.value());

      keys_info_.erase(info_it);
    }
  }

  void TouchInternal(const K& key, KeyInfo& info) {
    // put to front of stack
    bool was_in_stack = info.stack_it.has_value();
    if (was_in_stack) {
      lir_stack_.splice(lir_stack_.begin(), lir_stack_, info.stack_it.value());
    } else {
      lir_stack_.push_front(key);
      info.stack_it = lir_stack_.begin();
    }

    if (was_in_stack && info.state != KeyState::LIR) {
      if (info.state == KeyState::DELETED) {
        deleted_keys_.erase(info.deleted_queue_it.value());
        info.deleted_queue_it = std::nullopt;
      }
      info.state = KeyState::LIR;
      ++lir_keys_count_;
    }

    if (info.queue_it.has_value()) {
      if (info.state == KeyState::LIR) {
        hir_queue_.erase(info.queue_it.value());
        info.queue_it = std::nullopt;
      } else {
        hir_queue_.splice(hir_queue_.begin(),
                          hir_queue_,
                          info.queue_it.value());
      }
    }

    PruneStack();
    PruneQueue();

    assert(lir_keys_count_ <= max_lir_keys_count_
               && hir_queue_.size() <= max_hir_keys_count_);
  }

 public:
  explicit LIRSPolicy(size_t size) :
      max_hir_keys_count_(std::max(size_t(1), size_t(size * 0.1))),
      max_lir_keys_count_(size - max_hir_keys_count_),
      max_history_size_(kMaxHistorySizeRatio * size) {
    if (size < 2) {
      throw std::runtime_error{
          std::format("Too small size (= {}) for DLIRSCache cache", size)};
    }
  }

  void Touch(const K& key) override {
    auto [it, ok] = keys_info_.insert({key, KeyInfo{}});
    auto& [_, info] = *it;
    if (!ok) {
      TouchInternal(key, info);
      return;
    }

    lir_stack_.push_front(key);
    info.stack_it = lir_stack_.begin();

    if (lir_keys_count_ < max_lir_keys_count_) {
      info.state = KeyState::LIR;
      ++lir_keys_count_;
      return;
    }

    info.state = KeyState::HIR;
    hir_queue_.push_front(key);
    info.queue_it = hir_queue_.begin();
    PruneStack();
    PruneQueue();
  }

  bool Contains(const K& key) const override {
    auto info_it = keys_info_.find(key);
    return info_it != keys_info_.end()
        && info_it->second.state != KeyState::DELETED;
  }

  void Resize(size_t new_size) override {
    max_hir_keys_count_ = new_size * 0.1;
    max_lir_keys_count_ = new_size - max_hir_keys_count_;
    PruneStack();
    PruneQueue();
    // if (new_size != max_hir_keys_count_ + max_lir_keys_count_) {
    //   throw std::runtime_error{"Not implemented"};
    // }
  }

  bool Erase(const K& key) {
    auto info_it = keys_info_.find(key);
    if (info_it == keys_info_.end()
        || info_it->second.state == KeyState::DELETED) {
      return false;
    }
    auto& info = info_it->second;

    if (info.state == KeyState::LIR) {
      this->lir_keys_count_ -= 1;
      info.state = KeyState::DELETED;
      deleted_keys_.push_front(key);
      info.deleted_queue_it = deleted_keys_.begin();
    } else if (info.state == KeyState::HIR) {
      hir_queue_.erase(info.queue_it.value());
      info.queue_it = std::nullopt;
      if (!info.stack_it.has_value()) {
        keys_info_.erase(info_it);
      } else {
        info.state = KeyState::DELETED;
        deleted_keys_.push_front(key);
        info.deleted_queue_it = deleted_keys_.begin();
      }
    }

    this->evict_callback_(key);

    PruneStack();
    PruneQueue();
    return true;
  }
};
