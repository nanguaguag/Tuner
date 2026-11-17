#include <gtest/gtest.h>

#include "pitchfinder/result_queue.h"

#include <random>
#include <thread>

TEST(ResultQueue, Simple) {
  pitchfinder::ResultQueue r(3);

  for (std::size_t i = 0; i < 2; ++i) {
    const auto val = static_cast<double>(i);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
    EXPECT_EQ(r.size(), 1);

    auto e_out = r.pop();
    EXPECT_EQ(e_out->dt, val);
    EXPECT_EQ(r.size(), 0);
  }
}

TEST(ResultQueue, Clear) {
  pitchfinder::ResultQueue r(3);

  for (std::size_t i = 0; i < 5; ++i) {
    const auto val = static_cast<double>(i);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
  }
  EXPECT_EQ(r.size(), 3);

  r.clear();
  EXPECT_EQ(r.size(), 0);

  // make sure that pushing works also after clear
  for (std::size_t i = 0; i < 2; ++i) {
    const auto val = static_cast<double>(i);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
    EXPECT_EQ(r.size(), 1);

    auto e_out = r.pop();
    EXPECT_EQ(e_out->dt, val);
    EXPECT_EQ(r.size(), 0);
  }
}

TEST(ResultQueue, PushPop) {
  pitchfinder::ResultQueue r(3);

  for (std::size_t i = 0; i < 8; ++i) {
    const auto val = static_cast<double>(i);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
    EXPECT_EQ(r.size(), 1);

    auto e_out = r.pop();
    EXPECT_EQ(e_out->dt, val);
    EXPECT_EQ(r.size(), 0);
  }
}

TEST(ResultQueue, PushPop2) {
  pitchfinder::ResultQueue r(3);

  auto e_in0 = r.create();
  e_in0->dt = 0;
  r.push(e_in0);
  EXPECT_EQ(r.size(), 1);

  for (std::size_t i = 1; i < 8; ++i) {
    const auto val = static_cast<double>(i);
    const auto val_prev = static_cast<double>(i - 1);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
    EXPECT_EQ(r.size(), 2);

    auto e_out = r.pop();
    EXPECT_EQ(e_out->dt, val_prev);
    EXPECT_EQ(r.size(), 1);
  }
}

TEST(ResultQueue, PushPop5) {
  const std::size_t capacity = 3;
  pitchfinder::ResultQueue r(capacity);

  std::size_t num_push_init = 5;
  for (std::size_t i = 0; i < num_push_init; ++i) {
    const auto val = static_cast<double>(i);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
    EXPECT_EQ(r.size(), std::min(i + 1, capacity));
  }

  for (std::size_t i = num_push_init; i < 4 * num_push_init; ++i) {
    const auto val = static_cast<double>(i);
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
    EXPECT_EQ(r.size(), capacity);

    const auto val_begin = static_cast<double>((i + 1) - capacity);
    auto e_out = r.pop();
    EXPECT_EQ(e_out->dt, val_begin);
    EXPECT_EQ(r.size(), capacity - 1);
  }
}

TEST(ResultQueue, PushPopRandom) {
  const std::size_t capacity = 7;
  pitchfinder::ResultQueue r(capacity);
  std::mt19937 gen(0);

  std::size_t count = 0;

  for (std::size_t icycle = 0; icycle < 100; ++icycle) {
    std::uniform_int_distribution<std::size_t> dist(0, 12);
    const auto num_push = dist(gen);
    for (std::size_t i = 0; i < num_push; ++i) {
      const auto val = static_cast<double>(count);
      ++count;
      auto e_in = r.create();
      e_in->dt = val;
      r.push(e_in);
    }

    const auto num_pop = std::min(dist(gen), r.size());
    for (std::size_t i = 0; i < num_pop; ++i) {
      const auto val_expect = static_cast<double>(count - r.size());
      auto e_out = r.pop();
      EXPECT_EQ(e_out->dt, val_expect);
    }
  }
}

TEST(ResultQueue, Blocking) {

  pitchfinder::ResultQueue r(3);
  const double val = 542;

  std::jthread j1([&] {
    auto e_out = r.pop();
    EXPECT_EQ(e_out->dt, val);
  });

  std::jthread j2([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto e_in = r.create();
    e_in->dt = val;
    r.push(e_in);
  });

  j1.join();
  j2.join();
}

TEST(ResultQueue, AbortBlocking1) {

  pitchfinder::ResultQueue r(3);

  std::jthread j1([&] {
    auto e_out = r.pop();
    EXPECT_FALSE(e_out);
  });

  std::jthread j2([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    r.abort_pop();
  });

  j1.join();
  j2.join();
}

TEST(ResultQueue, AbortBlocking2) {

  pitchfinder::ResultQueue r(3);

  std::jthread j1([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto e_out = r.pop();
    EXPECT_FALSE(e_out);
  });

  std::jthread j2([&] { r.abort_pop(); });

  j1.join();
  j2.join();
}
