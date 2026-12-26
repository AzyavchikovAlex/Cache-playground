#include <gtest/gtest.h>

#include "CacheImplementations/LRUPolicy.h"

TEST(LRU, EraseOldKeys) {
  const size_t capacity = 2;
  auto lru = std::make_unique<LRUPolicy<int>>(capacity);
  lru->SetEvictCallback([](int key) {
    ASSERT_EQ(key, 1);
  });

  lru->Touch(1);
  lru->Touch(2);
  lru->Touch(3);

  ASSERT_FALSE(lru->Contains(1));
  ASSERT_TRUE(lru->Contains(2));
  ASSERT_TRUE(lru->Contains(3));
}


TEST(LRU, UpdateKeysTimestamp) {
  const size_t capacity = 2;
  auto lru = std::make_unique<LRUPolicy<int>>(capacity);
  lru->SetEvictCallback([](int key) {
    ASSERT_EQ(key, 2);
  });

  lru->Touch(1);
  lru->Touch(2);
  lru->Touch(1);
  lru->Touch(3);

  ASSERT_FALSE(lru->Contains(2));
  ASSERT_TRUE(lru->Contains(1));
  ASSERT_TRUE(lru->Contains(3));
}
