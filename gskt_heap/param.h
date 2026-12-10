#ifndef GSKT_HEAP_PARAM_H
#define GSKT_HEAP_PARAM_H

#define MAX_INSERT_PACKAGE 25000000
inline const char *filename = "your dataset";

static constexpr int meminkb_all = 1000;
static constexpr double heap_ratio = 0.2;
static constexpr int capacity_init = meminkb_all * heap_ratio * 1024 * 8 / 64;

static constexpr int hash_num_init = 4;
static constexpr int meminkb_init = meminkb_all * (1-heap_ratio);
static constexpr int filter_memory_percent_ecf_init = 5;
static constexpr int filter_memory_percent_couper_init = 5;

static constexpr int hll_width = 128;
static constexpr int hll_bits = 5;
static constexpr int thre = (1<<hll_bits)-1;

static constexpr int ecf_cols = 8;
static constexpr int ecf_bits = 8 + 32 + 32 + hll_width * hll_bits;
static constexpr int ecf_threshold = 4;

static constexpr int hash_seed1 = 750, hash_seed2 = 1000;

static constexpr int threshold_init = 500;

inline uint32_t key_evict{};
inline uint8_t* value_evict = new uint8_t[hll_width]{};

#endif //GSKT_HEAP_PARAM_H