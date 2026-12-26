#include <gtest/gtest.h>
#include <memory>
#include <vector>

#include "CacheImplementations/cache_interface.h"
#include "CacheImplementations/LFUPolicy.h"
#include "CacheImplementations/LRFUPolicy.h"
#include "CacheImplementations/AdaptiveReplacementPolicy.h"
#include "CacheImplementations/LIRSPolicy.h"
#include "CacheImplementations/LIRS2Policy.h"
#include "CacheImplementations/DLIRSPolicy.h"
#include "CacheImplementations/AdaptiveHybridPolicy.h"


template<typename PolicyT>
class SeqScanToleranceTest : public testing::Test {
 protected:
  std::unique_ptr<KeyReplacementPolicy<int>> Create(size_t capacity) {
    return std::make_unique<PolicyT>(capacity);
  }
};

using SeqScanTolerantPolicyTypes = testing::Types<
    LFUPolicy<int>,
    LRFUPolicy<int>,
    AdaptiveReplacementPolicy<int>,
    LIRSPolicy<int>,
    DLIRSPolicy<int>,
    LIRS2Policy<int>,
    AdaptiveHybridPolicy<int>
>;

TYPED_TEST_SUITE(SeqScanToleranceTest, SeqScanTolerantPolicyTypes);

TYPED_TEST(SeqScanToleranceTest, UpdateEvictCallback) {
  auto policy = this->Create(10);

  for (int repetition = 0; repetition < 20; ++repetition) {
    for (int hot_key = 0; hot_key < 5; ++hot_key) {
      policy->Touch(hot_key);
    }
  }

  for (int i = 100; i < 200; ++i) {
    policy->Touch(i);
  }

  for (int hot_key = 0; hot_key < 5; ++hot_key) {
    ASSERT_TRUE(policy->Contains(hot_key));
  }
}