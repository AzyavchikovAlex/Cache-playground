#include <iostream>
#include <format>
#include <cmath>
#include <regex>

#include "CacheImplementations/LRUPolicy.h"
#include "CacheImplementations/LFUPolicy.h"
#include "CacheImplementations/LRFUPolicy.h"
#include "CacheImplementations/AdaptiveReplacementPolicy.h"
#include "CacheImplementations/LIRSPolicy.h"
#include "CacheImplementations/LIRS2Policy.h"
#include "CacheImplementations/DLIRSPolicy.h"
#include "CacheImplementations/OPTPolicy.h"
#include "CacheImplementations/AdaptiveHybridPolicy.h"
#include "Datasets/dataset_parser.h"
#include "metrics.h"

const double kMaxCacheFraction = 0.02;
const double kMinCacheFraction = 0.0008;

std::vector<size_t> GenerateCacheSizes(size_t min_size,
                                       size_t max_size,
                                       size_t num_points) {
  std::vector<size_t> sizes;
  if (num_points == 0) return sizes;
  if (num_points == 1) {
    sizes.push_back(min_size);
    return sizes;
  }

  const double p = 1.7;
  for (size_t i = 0; i < num_points; ++i) {
    double t = double(i) / double(num_points - 1);

    double scaled_t = std::pow(t, p);

    size_t current_size =
        min_size + std::round(scaled_t * double(max_size - min_size));

    if (sizes.empty() || current_size > sizes.back()) {
      sizes.push_back(current_size);
    } else {
      sizes.push_back(sizes.back() + 1);
    }
  }

  for (unsigned long& size : sizes) {
    if (size > max_size) {
      size = max_size;
    }
  }
  sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());

  return sizes;
}

int main(int argc, char* argv[]) {
  if (argc <= 2) {
    throw std::runtime_error{"Too few arguments"};
  }

  std::string cache_name = argv[1];
  std::string dataset_path = argv[2];

  auto dataset = ParseDataset(dataset_path);
  size_t dataset_size = GetDatasetSize(dataset);
  size_t max_size = std::ceil(dataset_size * kMaxCacheFraction);
  size_t min_size = std::floor(dataset_size * kMinCacheFraction);
  auto testing_sizes = GenerateCacheSizes(min_size, max_size, 20);

  for (auto size : testing_sizes) {
    double cache_fraction = double(size) / double(dataset_size);

    auto cache_factory =
        [size, &cache_name, &any_dataset = dataset]<typename T>() -> AnyPolicy {
          if (cache_name == "lru") {
            return std::shared_ptr<LRUPolicy<T>>(new LRUPolicy<T>(size));
          } else if (cache_name == "lfu") {
            return std::shared_ptr<LFUPolicy<T>>(new LFUPolicy<T>(size));
          } else if (std::regex_match(cache_name,
                                      std::regex(R"(^lfu-\d+$)"))) {
            auto frequency_capacity = std::stoll(cache_name.substr(4));
            return std::shared_ptr<LFUPolicy<T>>(
                new LFUPolicy<T>(size, frequency_capacity));
          } else if (cache_name == "lrfu") {
            return std::shared_ptr<LRFUPolicy<T>>(new LRFUPolicy<T>(size));
          } else if (cache_name == "arc") {
            return std::shared_ptr<AdaptiveReplacementPolicy<T>>(
                new AdaptiveReplacementPolicy<T>(size));
          } else if (cache_name == "lirs") {
            return std::shared_ptr<LIRSPolicy<T>>(new LIRSPolicy<T>(size));
          } else if (cache_name == "dlirs") {
            return std::shared_ptr<DLIRSPolicy<T>>(new DLIRSPolicy<T>(size));
          } else if (cache_name == "lirs2") {
            return std::shared_ptr<LIRS2Policy<T>>(new LIRS2Policy<T>(size));
          } else if (cache_name == "adapt-lirs2-lru") {
            auto lru = std::shared_ptr<LRUPolicy<int64_t>>
                (new LRUPolicy<int64_t>(size));
            auto lirs2 = std::shared_ptr<LIRS2Policy<int64_t>>
                (new LIRS2Policy<int64_t>(size));
            return std::shared_ptr<AdaptiveHybridPolicy<int64_t>>
                (new AdaptiveHybridPolicy<int64_t>({lirs2, lru},
                                                   size));
          } else if (cache_name == "adapt-lru-lirs2") {
            auto lru = std::shared_ptr<LRUPolicy<int64_t>>
                (new LRUPolicy<int64_t>(size));
            auto lirs2 = std::shared_ptr<LIRS2Policy<int64_t>>
                (new LIRS2Policy<int64_t>(size));
            return std::shared_ptr<AdaptiveHybridPolicy<int64_t>>
                (new AdaptiveHybridPolicy<int64_t>({lru, lirs2},
                                                   size));
          } else if (cache_name == "opt") {
            try {
              auto& dataset = std::get<Dataset<T>>(any_dataset);
              return std::shared_ptr<OPTPolicy<T>>(new OPTPolicy<T>(size,
                                                                    dataset.keys.begin(),
                                                                    dataset.keys.end()));
            } catch (const std::bad_variant_access&) {
              throw std::runtime_error{
                  "Mismatched types: variant does not contain the expected Dataset<T>"};
            }
          }
          throw std::runtime_error{
              std::format("Unexpected cache name {}", cache_name)};
        };

    auto m = MeasureCachePolicy(dataset, cache_factory);

    auto accuracy = m.GetAccuracy();
    std::cout << size << "\t" << cache_fraction << "\t" << accuracy << "\n";
  }
  return 0;
}
