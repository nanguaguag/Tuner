#include <gtest/gtest.h>

#include "pitchfinder/chunk_generator.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <stop_token>
#include <thread>

namespace {
void test_resize(pitchfinder::ChunkGenerator &i, std::size_t capacity_new,
                 std::mt19937 &gen) {
  std::size_t num_push = 5;
  std::int32_t sample_rate = 1;
  std::uniform_int_distribution<std::size_t> gen_pushpop(0, 2 * i.capacity());
  std::uniform_int_distribution<int> gen_popend(0, 1);
  std::size_t push_range = 5;
  std::size_t pop_range = 5;
  std::vector<float> obtain_buffer(2 * i.capacity());
  bool pop_at_end = gen_popend(gen) == 0;

  auto details = i.obtain_available(obtain_buffer, 0);
  std::size_t index = details.index_begin + details.chunk_size;

  for (std::size_t ipush = 0; ipush < num_push; ++ipush) {
    const auto push_size = gen_pushpop(gen);
    std::vector<float> push_buf(gen_pushpop(gen));
    std::iota(push_buf.begin(), push_buf.end(), index);
    i.push(push_buf, sample_rate);
    index += push_buf.size();
    i.obtain_available(obtain_buffer, gen_pushpop(gen));
  }
  if (pop_at_end)
    i.obtain_available(obtain_buffer, gen_pushpop(gen));

  details = i.obtain_available(obtain_buffer, 0);
  auto details2 = i.obtain_last(obtain_buffer, /*include_soft_deleted=*/false);
  EXPECT_EQ(details.index_begin, details2.index_begin);
  EXPECT_EQ(details.chunk_size, details2.chunk_size);
  EXPECT_EQ(details.sample_rate, details2.sample_rate);
  details2 = i.obtain_last(obtain_buffer, /*include_soft_deleted=*/true);
  EXPECT_GE(details2.chunk_size, details.chunk_size);

  const auto size_before = details.chunk_size;
  const auto capacity_before = i.capacity();
  i.resize(capacity_new);
  EXPECT_EQ(i.capacity(), capacity_new);

  details = i.obtain_available(obtain_buffer, 0);
  const auto size_after = details.chunk_size;
  const auto expected_size = std::min(i.capacity(), size_before);
  EXPECT_EQ(size_after, expected_size);

  for (std::size_t j = 0; j < details.chunk_size; ++j) {
    EXPECT_EQ(obtain_buffer[j], index - size_after + j);
  }

  details2 = i.obtain_last(obtain_buffer, /*include_soft_deleted=*/true);
  for (std::size_t j = 0; j < details2.chunk_size; ++j) {
    EXPECT_EQ(obtain_buffer[j], details2.index_begin + j);
  }
}
} // namespace

TEST(ChunkGenerator, Simple) {
  const std::size_t num_data = 100;
  const std::size_t num_obtain = 10;
  const std::size_t num_drop = 3;
  const std::int32_t sample_rate = 432;
  std::vector<float> input(num_data);

  for (std::size_t i = 0; i < num_data; ++i)
    input[i] = static_cast<float>(i);

  pitchfinder::ChunkGenerator chunks_noblock(input, sample_rate);
  pitchfinder::ChunkGenerator chunks_block(input, sample_rate);

  std::vector<float> obtain(num_obtain);
  std::size_t drop_counter = 0;
  std::size_t num_checks_nonblocking = 0;
  std::size_t num_checks_blocking = 0;
  std::stop_token stoken;

  auto details = chunks_noblock.obtain_available(obtain, num_drop);
  EXPECT_EQ(details.sample_rate, sample_rate);

  while (details.chunk_size > 0) {
    for (std::size_t i = 0; i < details.chunk_size; ++i) {
      ++num_checks_nonblocking;
      EXPECT_EQ(static_cast<std::size_t>(std::round(obtain[i])),
                i + drop_counter);
    }

    // check blocking obtain, but only if we can really fill the buffer.
    if (details.chunk_size == obtain.size()) {
      auto details2 = chunks_block.obtain_blocking(obtain, num_drop, stoken);
      EXPECT_EQ(details2.sample_rate, sample_rate);
      for (std::size_t i = 0; i < details2.chunk_size; ++i) {
        ++num_checks_blocking;
        EXPECT_EQ(static_cast<std::size_t>(std::round(obtain[i])),
                  i + drop_counter);
      }
    }
    details = chunks_noblock.obtain_available(obtain, num_drop);
    drop_counter += num_drop;
  }

  // std::cout << "checked nonblocking: " << num_checks_nonblocking <<
  // std::endl; std::cout << "checked blocking   : " << num_checks_blocking <<
  // std::endl;
  EXPECT_GT(num_checks_nonblocking, 0);
  EXPECT_GT(num_checks_blocking, 0);
}

TEST(ChunkGenerator, Push) {
  const std::size_t num_data = 100;
  const std::size_t num_push = 2;
  const std::size_t num_obtain = 10;
  const std::size_t num_drop = 3;
  const std::size_t sample_rate = 324;
  std::vector<float> input(num_data);

  for (std::size_t i = 0; i < num_data; ++i)
    input[i] = static_cast<float>(i);

  pitchfinder::ChunkGenerator chunks_noblock(input, sample_rate);
  pitchfinder::ChunkGenerator chunks_block(input, sample_rate);

  std::vector<float> obtain(num_obtain);
  std::vector<float> push_buffer(num_push);
  std::size_t drop_counter = 0;
  std::size_t push_counter = num_data;
  std::size_t num_checks_nonblocking = 0;
  std::size_t num_checks_blocking = 0;
  std::stop_token stoken;

  auto details = chunks_noblock.obtain_available(obtain, num_drop);
  std::size_t num_drop_actual = std::min(details.chunk_size, num_drop);
  std::size_t cycle = 0;
  while (details.chunk_size > num_push) {
    for (std::size_t i = 0; i < details.chunk_size; ++i) {
      ++num_checks_nonblocking;
      EXPECT_EQ(static_cast<std::size_t>(std::round(obtain[i])),
                i + drop_counter);
    }

    // check blocking obtain, but only if we can really fill the buffer.
    if (details.chunk_size == obtain.size()) {
      auto details2 = chunks_block.obtain_blocking(obtain, num_drop, stoken);
      EXPECT_EQ(details2.sample_rate, sample_rate);

      for (std::size_t i = 0; i < details2.chunk_size; ++i) {
        ++num_checks_blocking;
        EXPECT_EQ(static_cast<std::size_t>(std::round(obtain[i])),
                  i + drop_counter);
      }
    }

    drop_counter += num_drop_actual;

    details = chunks_noblock.obtain_available(obtain, num_drop);
    num_drop_actual = std::min(details.chunk_size, num_drop);

    for (std::size_t i = 0; i < num_push; ++i) {
      push_buffer[i] = static_cast<float>(push_counter + i);
      // std::cout << push_buffer[i] << std::endl;
    }
    chunks_block.push(push_buffer, sample_rate);
    chunks_noblock.push(push_buffer, sample_rate);
    push_counter += num_push;

    ++cycle;
  }

  // std::cout << "checked nonblocking: " << num_checks_nonblocking <<
  // std::endl; std::cout << "checked blocking   : " << num_checks_blocking <<
  // std::endl;
  EXPECT_GT(num_checks_nonblocking, 0);
  EXPECT_GT(num_checks_blocking, 0);
}

TEST(ChunkGenerator, Blocking) {

  pitchfinder::ChunkGenerator chunks(10);
  std::int32_t sample_rate = 543;

  std::jthread j1([&](std::stop_token stoken) {
    std::vector<float> obtain(5);
    auto details = chunks.obtain_blocking(obtain, obtain.size(), stoken);
    EXPECT_EQ(details.sample_rate, sample_rate);
    for (std::size_t i = 0; i < obtain.size(); ++i) {
      EXPECT_EQ(static_cast<std::size_t>(std::round(obtain[i])), i);
    }
  });

  // thread 2 obtains a bit after thread 1, so that we can check the second
  // half of the values
  std::jthread j2([&](std::stop_token stoken) {
    std::vector<float> obtain(5);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto details = chunks.obtain_blocking(obtain, obtain.size(), stoken);
    EXPECT_EQ(details.sample_rate, sample_rate);
    for (std::size_t i = 0; i < obtain.size(); ++i) {
      EXPECT_EQ(static_cast<std::size_t>(std::round(obtain[i])), i + 5);
    }
  });

  std::vector<float> data(10);
  for (std::size_t i = 0; i < data.size(); ++i) {
    data[i] = static_cast<float>(i);
  }
  chunks.push(data, sample_rate);
  j1.join();
  j2.join();
}

TEST(ChunkGenerator, AbortBlocking1) {
  pitchfinder::ChunkGenerator chunks(10);
  const std::int32_t sample_rate = 32;

  std::jthread j1([&](std::stop_token stoken) {
    std::vector<float> obtain(5);
    // sleep here, such that abort comes first
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    auto details = chunks.obtain_blocking(obtain, obtain.size(), stoken);
    // we never add data, so this cannot succeed
    EXPECT_EQ(details.chunk_size, 0);
  });

  j1.request_stop();
  j1.join();
}

TEST(ChunkGenerator, AbortBlocking2) {
  pitchfinder::ChunkGenerator chunks(10);
  const std::int32_t sample_rate = 32;

  std::jthread j1([&](std::stop_token stoken) {
    std::vector<float> obtain(5);
    auto details = chunks.obtain_blocking(obtain, obtain.size(), stoken);
    // we never add data, so this cannot succeed
    EXPECT_EQ(details.chunk_size, 0);
  });

  // sleep here, such that obtain_blocking comes first
  std::this_thread::sleep_for(std::chrono::milliseconds(5));

  j1.request_stop();
  j1.join();
}

TEST(ChunkGenerator, Resize) {
  std::mt19937 gen(0);
  std::uniform_int_distribution<std::size_t> gen_size(0, 30);
  std::uniform_int_distribution<std::size_t> gen_resize(0, 60);
  for (std::size_t j = 0; j < 50000; ++j) {
    pitchfinder::ChunkGenerator i(gen_size(gen));
    const auto capacity_new = gen_resize(gen);
    test_resize(i, capacity_new, gen);
  }
}

TEST(ChunkGenerator, Resize2) {
  std::mt19937 gen(0);
  pitchfinder::ChunkGenerator i(20);

  std::uniform_int_distribution<std::size_t> gen_resize(0, 60);
  for (std::size_t j = 0; j < 50000; ++j) {
    const auto capacity_new = gen_resize(gen);
    test_resize(i, capacity_new, gen);
  }
}
TEST(ChunkGenerator, Multithreaded2) {
  pitchfinder::ChunkGenerator i(543);
  std::atomic_bool stop = false;
  std::jthread t1([&] {
    std::vector<float> data(543);
    std::span data_s(data);
    std::mt19937 gen(0);
    std::uniform_int_distribution<std::size_t> gen_num_push(0, data.size());
    std::size_t count = 0;
    for (std::size_t k = 0; k < 100000; ++k) {
      auto num_push = gen_num_push(gen);
      for (std::size_t j = 0; j < num_push; ++j) {
        data[j] = static_cast<float>(count);
        ++count;
      }
      i.push(data_s.first(num_push), 48000);
    }
  });

  std::jthread t2([&](std::stop_token stoken) {
    std::vector<float> data(43);
    std::vector<float> data2(700);
    while (!stoken.stop_requested()) {
      auto d2 = i.obtain_last(data2, /*include_soft_deleted=*/true);
      for (std::size_t j = 0; j < d2.chunk_size; ++j) {
        EXPECT_EQ(data2[j], static_cast<float>(d2.index_begin + j));
      }
      auto d = i.obtain_blocking(data, /*drop=*/data.size(), stoken);
      for (std::size_t j = 0; j < d.chunk_size; ++j) {
        EXPECT_EQ(data[j], static_cast<float>(d.index_begin + j));
      }
    }
  });
  t1.join();
}
