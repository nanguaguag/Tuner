#include "pitchfinder/wave_reader.h"

#include <bit>
#include <cstdint>
#include <format>
#include <fstream>
#include <ios>
#include <limits>
#include <span>
#include <stdexcept>

namespace pitchfinder {
namespace {

enum class DataType { Unknown, Short, Int, Float, Double };

struct WaveFormat {
  std::int16_t format; // 1->int, 3->float
  std::int16_t num_channels;
  std::int32_t sample_rate; // blocks per second
  std::int32_t bytes_per_second;
  std::int16_t bytes_per_block; // num samples * num channels
  std::int16_t bits_per_sample; // e.g. float -> 32
};

struct WaveFact {
  std::int32_t sample_length; // num_channels * num blocks
};

template <typename T> T swap_endianness(T in) {
  static_assert(sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 ||
                    sizeof(T) == 8,
                "endianness swap not implemented for given size.");
  if constexpr (sizeof(T) == 2) {
    auto as_uint = std::bit_cast<std::uint16_t>(in);
    auto swapped = __builtin_bswap16(as_uint);
    return std::bit_cast<T>(swapped);
  } else if constexpr (sizeof(T) == 4) {
    auto as_uint = std::bit_cast<std::uint32_t>(in);
    auto swapped = __builtin_bswap32(as_uint);
    return std::bit_cast<T>(swapped);
  } else if constexpr (sizeof(T) == 8) {
    auto as_uint = std::bit_cast<std::uint64_t>(in);
    auto swapped = __builtin_bswap64(as_uint);
    return std::bit_cast<T>(swapped);
  }
  return in;
}

template <typename T> T little_to_native(T in) {
  static_assert(std::endian::native == std::endian::big ||
                std::endian::native == std::endian::little);

  if constexpr (std::endian::native == std::endian::big) {
    return swap_endianness(in);
  }

  return in;
}

template <typename T> T read_le(std::ifstream &f) {
  T v;
  f.read(reinterpret_cast<char *>(&v), sizeof(T));
  return little_to_native(v);
}

WaveFormat read_format(std::ifstream &f) {
  auto size = read_le<std::int32_t>(f);
  WaveFormat result{
      read_le<std::int16_t>(f), // format
      read_le<std::int16_t>(f), // num_channels
      read_le<std::int32_t>(f), // sample_rate
      read_le<std::int32_t>(f), // bytes_per_second
      read_le<std::int16_t>(f), // bytes_per_block
      read_le<std::int16_t>(f)  // bits_per_sample
  };
  f.seekg(size - 16, std::ios_base::cur);
  return result;
}

WaveFact read_fact(std::ifstream &f) {
  auto size = read_le<std::int32_t>(f);
  WaveFact result{
      read_le<std::int32_t>(f) // sample_length
  };
  f.seekg(size - 4, std::ios_base::cur);
  return result;
}

template <typename TOut, typename TIn>
std::span<TOut> span_cast(std::span<TIn> c) {
  return std::span<TOut>(reinterpret_cast<TOut *>(c.data()),
                         reinterpret_cast<TOut *>(c.data() + c.size()));
}

template <typename T>
std::vector<float> compute_samples(std::span<char> raw_data, T max_value,
                                   std::int16_t channels) {
  const auto num_channels = static_cast<std::size_t>(channels);
  auto normalize = static_cast<float>(
      1 / (static_cast<double>(max_value) * static_cast<double>(channels)));
  auto samples = span_cast<T>(raw_data);
  std::vector<float> result(samples.size() / num_channels);

  for (std::size_t i = 0; i < result.size(); ++i) {
    float v = 0;
    for (std::size_t ichannel = 0; ichannel < channels; ++ichannel) {
      v += static_cast<float>(
          little_to_native(samples[i * num_channels + ichannel]));
    }
    result[i] = normalize * v;
  }
  return result;
}

} // namespace

Samples read_wave(const std::string &filename) {
  std::ifstream f(filename, std::ios_base::binary);
  if (!f) {
    throw std::runtime_error(
        std::format("wave_reader: Failed to open wave file \"{}\"", filename));
  }
  std::string bytes(4, '\0');
  f.read(bytes.data(), 4);

  if (bytes != "RIFF") {
    throw std::runtime_error(
        std::format("wave_reader: File \"{}\"is not a wave file, since it "
                    "doesn't start with \"RIFF\".",
                    filename));
  }

  // remaining size of file content, not needed
  f.seekg(4, std::ios_base::cur);

  f.read(bytes.data(), 4);
  if (bytes != "WAVE") {
    throw std::runtime_error(
        std::format("wave_reader: File \"{}\"is not a wave file, since it "
                    "doesn't contain \"WAVE\" at the right place.",
                    filename));
  }

  f.read(bytes.data(), 4);

  std::int32_t sample_rate = 0;
  std::int16_t channels = 0;
  auto data_type = DataType::Unknown;

  while (bytes != "data") {
    if (bytes == "fmt ") {
      const auto format = read_format(f);
      sample_rate = format.sample_rate;
      channels = format.num_channels;
      if (format.format == 1 && format.bits_per_sample == 16) {
        data_type = DataType::Short;
      } else if (format.format == 1 && format.bits_per_sample == 32) {
        data_type = DataType::Int;
      } else if (format.format == 3 && format.bits_per_sample == 32) {
        data_type = DataType::Float;
      } else if (format.format == 3 && format.bits_per_sample == 64) {
        data_type = DataType::Double;
      } else {
        throw std::runtime_error(
            std::format("wave_reader: Unknown datatype for format {} and bits "
                        "{}, in wave file \"{}\".",
                        format.format, format.bits_per_sample, filename));
      }
    } else if (bytes == "fact") {
      read_fact(f); // fact not needed for float and pcm data
    } else {
      throw std::runtime_error(
          std::format(R"(wave_reader: Unknown tag "{}" in wave file "{}".)",
                      bytes, filename));
    }
    f.read(bytes.data(), 4);
  }

  // read data
  const auto num_data_bytes = read_le<std::int32_t>(f);
  std::vector<char> raw_data(num_data_bytes);
  f.read(raw_data.data(), num_data_bytes);

  std::vector<float> result;
  switch (data_type) {
  case DataType::Short: {
    result = compute_samples(raw_data, std::numeric_limits<std::int16_t>::max(),
                             channels);
    break;
  }
  case DataType::Int:
    result = compute_samples(raw_data, std::numeric_limits<std::int32_t>::max(),
                             channels);
    break;
  case DataType::Float:
    result = compute_samples(raw_data, static_cast<float>(1), channels);
    break;
  case DataType::Double:
    result = compute_samples(raw_data, static_cast<double>(1), channels);
    break;
  case DataType::Unknown:
    throw std::runtime_error(
        std::format("wave_reader: samples in wave file \"{}\" cannot be "
                    "computed for unknown data type",
                    filename));
  }
  return {sample_rate, result};
}

} // namespace pitchfinder
