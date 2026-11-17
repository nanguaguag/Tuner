#include <gtest/gtest.h>

#include <pitchfinder/minmax.h>

TEST(Minmax, LocalMinSingle) {
  std::vector<int> values(30, 1);
  const std::size_t first_min = 5;
  values[first_min] = 0;

  auto r = pitchfinder::find_first_local_minimum<1>(values);
  EXPECT_EQ(r, first_min);

  r = pitchfinder::find_first_local_minimum<2>(values);
  EXPECT_EQ(r, first_min);

  r = pitchfinder::find_first_local_minimum<3>(values);
  EXPECT_EQ(r, first_min);
}

TEST(Minmax, LocalMinTwo) {
  std::vector<int> values(30, 1);
  const std::size_t first_min = 5;
  values[first_min] = 0;

  values[2 * first_min] = 0;

  auto r = pitchfinder::find_first_local_minimum<1>(values);
  EXPECT_EQ(r, first_min);

  r = pitchfinder::find_first_local_minimum<2>(values);
  EXPECT_EQ(r, first_min);

  r = pitchfinder::find_first_local_minimum<3>(values);
  EXPECT_EQ(r, first_min);
}

TEST(Minmax, LocalMinUpDown) {
  std::vector<int> values(30, 10);
  const std::size_t first_min = 5;
  values[first_min - 2] = 8;
  values[first_min - 1] = 9;
  values[first_min] = 7;
  values[first_min + 1] = 8;
  values[first_min + 2] = 9;

  auto r = pitchfinder::find_first_local_minimum<1>(values);
  EXPECT_EQ(r, first_min - 2);

  r = pitchfinder::find_first_local_minimum<2>(values);
  EXPECT_EQ(r, first_min);

  r = pitchfinder::find_first_local_minimum<3>(values);
  EXPECT_EQ(r, first_min);
}

TEST(Minmax, LocalMinConst) {
  std::vector<int> values(30, 10);

  // no min -> 0 returned

  auto r = pitchfinder::find_first_local_minimum<1>(values);
  EXPECT_EQ(r, 0);

  r = pitchfinder::find_first_local_minimum<2>(values);
  EXPECT_EQ(r, 0);

  r = pitchfinder::find_first_local_minimum<3>(values);
  EXPECT_EQ(r, 0);
}

TEST(Minmax, MinBound) {
  std::vector<int> values(30, 10);

  values[1] = 0;
  auto r = pitchfinder::find_first_local_minimum<3>(values);
  // value within first radius values -> 0 returned
  EXPECT_EQ(r, 0);
}

TEST(Minmax, MaxBound) {
  std::vector<int> values(30, 10);

  values[values.size() - 2] = 0;
  auto r = pitchfinder::find_first_local_minimum<3>(values);
  // value within last radius values -> 0 returned
  EXPECT_EQ(r, 0);
}

TEST(Minmax, Small) {
  // small vectors won't be checked, but just 0 returned
  std::vector<int> values(3, 10);
  values[1] = 0;
  auto r = pitchfinder::find_first_local_minimum<3>(values);
  EXPECT_EQ(r, 0);
}
