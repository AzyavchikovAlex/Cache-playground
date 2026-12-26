#pragma once

#include <unordered_map>
#include <list>

template<typename V>
class LinkedHashSet {
 private:
  std::unordered_map<V, typename std::list<V>::iterator> positions_;
  std::list<V> values_;

 public:
  LinkedHashSet() = default;
  ~LinkedHashSet() = default;

  size_t Size() const {
    return values_.size();
  }

  bool Empty() const {
    return values_.empty();
  }

  const V& Back() const {
    return values_.back();
  }

  void PopBack() {
    positions_.erase(values_.back());
    values_.pop_back();
  }

  void PushFront(const V& value) {
    auto [position_it, inserted] = positions_.try_emplace(value);

    if (!inserted) {
      values_.splice(values_.begin(), values_, position_it->second);
    } else {
      values_.push_front(value);
      position_it->second = values_.begin();
    }
  }

  bool Contains(const V& value) const {
    return positions_.contains(value);
  }

  bool Erase(const V& value) {
    auto position_it = positions_.find(value);
    if (position_it != positions_.end()) {
      values_.erase(position_it->second);
      positions_.erase(position_it);
      return true;
    }
    return false;
  }

};