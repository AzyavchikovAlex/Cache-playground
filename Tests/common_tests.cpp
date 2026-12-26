#include <gtest/gtest.h>
#include <memory>
#include <vector>

#include "CacheImplementations/cache_interface.h"
#include "CacheImplementations/LRUPolicy.h"
#include "CacheImplementations/LFUPolicy.h"
#include "CacheImplementations/LRFUPolicy.h"
#include "CacheImplementations/AdaptiveReplacementPolicy.h"
#include "CacheImplementations/LeCaR.h"
#include "CacheImplementations/LIRSPolicy.h"
#include "CacheImplementations/LIRS2Policy.h"
#include "CacheImplementations/DLIRSPolicy.h"
#include "CacheImplementations/AdaptiveHybridPolicy.h"

template<typename PolicyT>
class KeyPolicyTest : public testing::Test {
 protected:
  std::unique_ptr<KeyReplacementPolicy<int>> Create(size_t capacity) {
    return std::make_unique<PolicyT>(capacity);
  }
};

using PolicyTypes = testing::Types<
    LRUPolicy<int>,
    LFUPolicy<int>,
    LRFUPolicy<int>,
    AdaptiveReplacementPolicy<int>,
    LIRSPolicy<int>,
    DLIRSPolicy<int>,
    LIRS2Policy<int>,
    AdaptiveHybridPolicy<int>
>;

TYPED_TEST_SUITE(KeyPolicyTest, PolicyTypes);

TYPED_TEST(KeyPolicyTest, TouchAndContains) {
  auto policy = this->Create(20);
  policy->Touch(10);
  policy->Touch(20);

  EXPECT_TRUE(policy->Contains(10));
  EXPECT_TRUE(policy->Contains(20));
}


TYPED_TEST(KeyPolicyTest, NoOverflow) {
  size_t cache_size = 10;
  auto policy = this->Create(cache_size);
  for (int i = 0; i < 100; ++i) {
    policy->Touch(i);
  }

  int actual_size = 0;
  for (int i = 0; i < 100; ++i) {
    if (policy->Contains(i)) {
      actual_size += 1;
    }
  }

  ASSERT_TRUE(actual_size <= cache_size);
}

TYPED_TEST(KeyPolicyTest, CallEvictCallback) {
  auto policy = this->Create(2);
  std::vector<int> evicted;

  policy->SetEvictCallback([&](const int& key) {
    evicted.push_back(key);
  });

  policy->Touch(1);
  policy->Touch(2);
  policy->Touch(3);
  policy->Touch(4);

  ASSERT_TRUE(!evicted.empty());
  EXPECT_FALSE(policy->Contains(evicted[0]));
}


TYPED_TEST(KeyPolicyTest, EvictReallyEvictsKey) {
  auto policy = this->Create(10);
  std::unordered_set<int> evicted;

  policy->SetEvictCallback([&](const int& key) {
    ASSERT_FALSE(policy->Contains(key));
    evicted.insert(key);
  });

  for (int i = 0; i < 100; ++i) {
    policy->Touch(i);
  }
  for (int i = 0; i < 100; ++i) {
    if (!evicted.contains(i)) {
      ASSERT_TRUE(policy->Contains(i));
    } else {
      ASSERT_FALSE(policy->Contains(i));
    }
  }
}

TYPED_TEST(KeyPolicyTest, RememberAllHotKeys) {
  const size_t cache_size = 6;
  auto policy = this->Create(cache_size);
  auto hot_keys = {42, 43, 44};
  for (int i = 0; i < 100; ++i) {
    policy->Touch(i);
    for (int hot_key : hot_keys) {
      policy->Touch(hot_key);
    }
  }
  for (int hot_key : hot_keys) {
    EXPECT_TRUE(policy->Contains(hot_key));
  }
}


TYPED_TEST(KeyPolicyTest, UpdateEvictCallback) {
  auto policy = this->Create(2);

  int callback_version = 1;
  policy->SetEvictCallback([&callback_version](int key) {
    ASSERT_EQ(callback_version, 1);
  });
  for (int i = 0; i < 10; ++i) {
    policy->Touch(i);
  }

  callback_version = 2;
  policy->SetEvictCallback([&callback_version](int key) {
    ASSERT_EQ(callback_version, 2);
  });
  for (int i = 0; i < 10; ++i) {
    policy->Touch(i);
  }
}

