#include <gtest/gtest.h>

#include "CacheImplementations/LFUPolicy.h"

TEST(LFU, EvictLeastFrequent) {
  auto policy = LFUPolicy<int>(2);

  for (int i = 0; i < 10; ++i) {
    policy.Touch(1);

    policy.Touch(2);
    policy.Touch(2);
  }
  policy.Touch(3);
  policy.Touch(3);

  ASSERT_FALSE(policy.Contains(1));
  ASSERT_TRUE(policy.Contains(2));
  ASSERT_TRUE(policy.Contains(3));
}

TEST(LFU, CountersDecaying) {
  auto policy = LFUPolicy<int>(2);

  for (int i = 0; i < 7; ++i) {
    policy.Touch(1);
  }

  for (int i = 0; i < 4; ++i) {
    policy.Touch(2);
  }
  ASSERT_TRUE(policy.Contains(1));
  ASSERT_TRUE(policy.Contains(2));

  policy.Touch(3);
  // Explanation:
  // 1 - 7 times | 2 - 4 times
  // 1 - 3 times | empty slot
  // 1 - 3 times | 3 - 1 times
  ASSERT_FALSE(policy.Contains(2));

  policy.Touch(3); // 1 - 3 times | 3 - 2 times
  policy.Touch(3); // 1 - 3 times | 3 - 3 times
  policy.Touch(4); // 3 - 1 times | 4 - 1 times
  ASSERT_FALSE(policy.Contains(1));
  ASSERT_TRUE(policy.Contains(3));
  ASSERT_TRUE(policy.Contains(4));

  policy.Touch(5); // 4 - 1 times | 5 - 1 times
  ASSERT_FALSE(policy.Contains(3));
  ASSERT_TRUE(policy.Contains(4));
  ASSERT_TRUE(policy.Contains(5));
}