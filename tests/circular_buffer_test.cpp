#include <gtest/gtest.h>

#include "pitchfinder/circular_buffer.h"

#include <iostream>
#include <numeric>
#include <random>

void test_push_obtain(std::size_t capacity) {
  pitchfinder::CircularBuffer<std::size_t> buffer(capacity);
  const std::size_t num_push = 100;
  const std::size_t num_obtain = 100;
  std::mt19937 gen(0);
  std::size_t num_add = 0;
  std::uniform_int_distribution<std::size_t> dist_obtain(0, 2 * capacity);
  std::uniform_int_distribution<std::size_t> dist_push(0, capacity / 5);

  for (std::size_t i = 0; i < num_push; ++i) {
    // increase maximum size to exceed capacity when buffer is full
    // we use 2 * ... since we can
    if (num_add > 2 * capacity) {
      dist_push = std::uniform_int_distribution<std::size_t>(0, 3 * capacity);
    }
    auto push_size = dist_push(gen);
    std::vector<std::size_t> data(push_size);
    std::iota(data.begin(), data.end(), num_add);
    num_add += push_size;
    // std::cout << "Adding " << data.size() << " values:"; // << std::endl;
    // for (auto v : data)
    //   std::cout << " " << v;
    // std::cout << std::endl;
    buffer.push(data);

    if (num_add >= capacity) {
      EXPECT_EQ(buffer.size(), capacity);
      EXPECT_EQ(buffer.size(/*include_soft_deleted=*/true), capacity);
      EXPECT_EQ(buffer.index_begin(), num_add - capacity);
    } else {
      EXPECT_EQ(buffer.size(), num_add);
      // nothing was dropped, so no extra soft deleted data
      EXPECT_EQ(buffer.size(/*include_soft_deleted=*/true), num_add);
      EXPECT_EQ(buffer.index_begin(), 0);
    }

    EXPECT_EQ(buffer.index_end(), num_add);

    auto [r1, r2] = buffer.obtain_all();
    EXPECT_EQ(r1.size() + r2.size(), buffer.size());

    // nothing was dropped, so this is not really different to the previous
    // check
    auto [r1s, r2s] = buffer.obtain_all(/*include_soft_deleted=*/true);
    EXPECT_EQ(r1s.size() + r2s.size(),
              buffer.size(/*include_soft_deleted=*/true));

    // std::cout << "r1.size() = " << r1.size() << ", r2.size() = " << r2.size()
    //           << ", ib = " << buffer.index_begin() << std::endl;
    for (std::size_t k = 0; k < r1.size(); ++k)
      EXPECT_EQ(r1[k], buffer.index_begin() + k);
    for (std::size_t k = 0; k < r2.size(); ++k)
      EXPECT_EQ(r2[k], buffer.index_begin() + r1.size() + k);

    for (std::size_t j = 0; j < num_obtain; ++j) {
      auto obtain_size = dist_obtain(gen);
      std::vector<std::size_t> data2(obtain_size);
      const auto num_obtain = buffer.obtain_first(data2);
      EXPECT_EQ(num_obtain, std::min(num_obtain, num_add));
      for (std::size_t k = 0; k < num_obtain; ++k) {
        EXPECT_EQ(data2[k], buffer.index_begin() + k);
      }

      const auto num_obtain_last = buffer.obtain_last(data2);
      EXPECT_EQ(num_obtain_last, std::min(num_obtain, num_add));
      for (std::size_t k = 1; k <= num_obtain_last; ++k) {
        EXPECT_EQ(data2[num_obtain_last - k], buffer.index_end() - k);
      }
    }
  }

  // test reset
  buffer.reset();
  EXPECT_EQ(buffer.size(), 0);
  EXPECT_EQ(buffer.index_begin(), 0);
  EXPECT_EQ(buffer.index_end(), 0);
  auto [r1, r2] = buffer.obtain_all();
  // reset also remove soft deleted data
  auto [r1s, r2s] = buffer.obtain_all(/* include_soft_deleted=*/true);
  EXPECT_EQ(r1s.size(), 0);
  EXPECT_EQ(r2s.size(), 0);

  std::vector<std::size_t> data(capacity);
  std::iota(data.begin(), data.end(), 0);
  buffer.push(data);
  std::tie(r1, r2) = buffer.obtain_all();
  EXPECT_EQ(r1.size() + r2.size(), capacity);
  std::tie(r1s, r2s) = buffer.obtain_all(/*include_soft_deleted=*/true);
  EXPECT_EQ(r1s.size() + r2s.size(), capacity);
  for (std::size_t k = 0; k < r1.size(); ++k)
    EXPECT_EQ(r1[k], buffer.index_begin() + k);
  for (std::size_t k = 0; k < r2.size(); ++k)
    EXPECT_EQ(r2[k], buffer.index_begin() + r1.size() + k);
}

void test_drop(std::size_t capacity) {
  pitchfinder::CircularBuffer<std::size_t> buffer(capacity);

  std::mt19937 gen(0);
  std::size_t num_add = 0;
  std::uniform_int_distribution<std::size_t> dist_push(0, capacity / 5);
  std::uniform_int_distribution<std::size_t> dist_drop(0, capacity / 20);

  std::size_t while_count = 0;
  while (true) {
    ++while_count;
    // increase maximum sitze to exceed capacity when buffer is full
    // we use 2 * ... since we can
    if (buffer.size() == capacity) {
      dist_push = std::uniform_int_distribution<std::size_t>(0, 5 * capacity);
      dist_drop = std::uniform_int_distribution<std::size_t>(0, 3 * capacity);
    } else if (num_add > 100 * capacity) {
      break;
    }
    auto push_size = dist_push(gen);
    auto drop_size = dist_drop(gen);
    std::vector<std::size_t> data(push_size);
    std::iota(data.begin(), data.end(), num_add);
    num_add += push_size;
    buffer.push(data);
    const auto size_before = buffer.size();
    const auto size_before_s = buffer.size(/*include_soft_deleted=*/true);
    const auto num_drop = buffer.drop(drop_size);
    const auto size_after = buffer.size();
    const auto size_after_s = buffer.size(/*include_soft_deleted=*/true);
    EXPECT_EQ(num_drop, std::min(size_before, drop_size));
    EXPECT_EQ(size_after, size_before - num_drop);
    // drop(), does not remove soft deleted data
    EXPECT_EQ(size_after_s, size_before_s);

    EXPECT_EQ(buffer.index_end(), num_add);

    auto [r1, r2] = buffer.obtain_all();
    EXPECT_EQ(r1.size() + r2.size(), buffer.size());
    for (std::size_t k = 0; k < r1.size(); ++k)
      EXPECT_EQ(r1[k], buffer.index_begin() + k);
    for (std::size_t k = 0; k < r2.size(); ++k)
      EXPECT_EQ(r2[k], buffer.index_begin() + r1.size() + k);

    auto [r1s, r2s] = buffer.obtain_all(/*include_soft_deleted=*/true);
    const auto buffer_size_s = buffer.size(/*include_soft_deleted=*/true);
    EXPECT_EQ(r1s.size() + r2s.size(), buffer_size_s);

    for (std::size_t k = 0; k < r1s.size(); ++k)
      EXPECT_EQ(r1s[k], buffer.index_end() - buffer_size_s + k);
    for (std::size_t k = 0; k < r2s.size(); ++k)
      EXPECT_EQ(r2s[k], buffer.index_end() + r1s.size() - buffer_size_s + k);
  }
}

void test_resize(pitchfinder::CircularBuffer<std::size_t> &i,
                 std::size_t capacity_new, std::mt19937 &gen) {
  std::size_t num_push = 5;
  std::uniform_int_distribution<std::size_t> gen_pushpop(0, 2 * i.capacity());
  std::uniform_int_distribution<int> gen_popend(0, 1);
  std::size_t push_range = 5;
  std::size_t pop_range = 5;
  bool pop_at_end = gen_popend(gen) == 0;

  std::size_t index = i.index_end();

  for (std::size_t ipush = 0; ipush < num_push; ++ipush) {
    const auto push_size = gen_pushpop(gen);
    std::vector<std::size_t> push_buf(gen_pushpop(gen));
    std::iota(push_buf.begin(), push_buf.end(), index);
    i.push(push_buf);
    index += push_buf.size();
    i.drop(gen_pushpop(gen));
  }
  if (pop_at_end)
    i.drop(gen_pushpop(gen));

  const auto size_before = i.size();
  const auto capacity_before = i.capacity();
  i.resize(capacity_new);
  EXPECT_EQ(i.capacity(), capacity_new);

  const auto size_after = i.size();
  const auto expected_size = std::min(i.capacity(), size_before);
  EXPECT_EQ(size_after, expected_size);

  std::vector<std::size_t> pop_buf(size_after);
  const auto ps = i.obtain_first(pop_buf);
  for (std::size_t j = 0; j < ps; ++j) {
    EXPECT_EQ(pop_buf[j], index - ps + j);
  }
}

TEST(CircularBuffer, PushObtain0) { test_push_obtain(0); }
TEST(CircularBuffer, PushObtain1) { test_push_obtain(1); }
TEST(CircularBuffer, PushObtain10) { test_push_obtain(10); }
TEST(CircularBuffer, PushObtain100) { test_push_obtain(100); }
TEST(CircularBuffer, PushObtain1000) { test_push_obtain(1000); }

TEST(CircularBuffer, Drop10) { test_drop(10); }
TEST(CircularBuffer, Drop100) { test_drop(100); }
TEST(CircularBuffer, Drop1000) { test_drop(1000); }

TEST(CircularBuffer, Simple) {
  std::size_t capacity = 41;
  pitchfinder::CircularBuffer<int> buffer(capacity);

  EXPECT_EQ(buffer.size(), std::size_t{0});
  EXPECT_EQ(buffer.index_begin(), std::size_t{0});
  EXPECT_EQ(buffer.index_end(), std::size_t{0});

  std::size_t num_data = 21;
  std::vector<int> data(num_data);
  std::iota(data.begin(), data.end(), 0);

  buffer.push(data);

  EXPECT_EQ(buffer.size(), data.size());
  EXPECT_EQ(buffer.index_begin(), std::size_t{0});
  EXPECT_EQ(buffer.index_end(), data.size());

  std::size_t num_obtain = 15;
  std::vector<int> obtain(num_obtain);

  std::size_t num_obtained = buffer.obtain_first(obtain);
  EXPECT_EQ(num_obtained, num_obtain);

  for (std::size_t i = 0; i < num_obtain; ++i) {
    EXPECT_EQ(obtain[i], static_cast<int>(i));
  }

  num_obtained = buffer.obtain_last(obtain);
  EXPECT_EQ(num_obtained, num_obtain);

  for (std::size_t i = 0; i < num_obtain; ++i) {
    EXPECT_EQ(obtain[i], static_cast<int>(data.size() - num_obtain + i));
  }
}

TEST(CircularBuffer, Resize) {
  std::mt19937 gen(0);
  std::uniform_int_distribution<std::size_t> gen_size(0, 30);
  std::uniform_int_distribution<std::size_t> gen_resize(0, 60);
  for (std::size_t j = 0; j < 50000; ++j) {
    pitchfinder::CircularBuffer<std::size_t> i(gen_size(gen));
    const auto capacity_new = gen_resize(gen);
    test_resize(i, capacity_new, gen);
  }
}

TEST(CircularBuffer, Resize2) {
  std::mt19937 gen(0);
  pitchfinder::CircularBuffer<std::size_t> i(30);
  std::uniform_int_distribution<std::size_t> gen_resize(0, 60);

  for (std::size_t j = 0; j < 50000; ++j) {
    const auto capacity_new = gen_resize(gen);
    test_resize(i, capacity_new, gen);
  }
}
