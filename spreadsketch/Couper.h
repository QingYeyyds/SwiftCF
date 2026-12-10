#ifndef SPREADSKETCH_COUPER_H
#define SPREADSKETCH_COUPER_H

#include <vector>
#include <bitset>
#include <array>

#include "SpreadSketch.h"

namespace metadata_1{
    uint32_t bits_bias;
    uint32_t uint32_pos;
    uint32_t inner_bias;
}

namespace metadata_2{
    uint32_t bits_bias;
    uint32_t uint32_pos;
    uint32_t inner_bias;
}

class Couper{
public:
    static const uint32_t bitmap_size = 12;
    static const uint32_t capacity = 9;
    static const uint32_t FULL_PAT  = (1 << bitmap_size) - 1;

    BOBHash32* hash = new BOBHash32(hash_seed2);
    BOBHash32* hash1 = new BOBHash32(hash_seed1);
    BOBHash32* hash2 = new BOBHash32(hash_seed1 + 1);

    uint32_t bitmap_num{};
    vector<uint32_t> raw{};
    array<double,bitmap_size + 1> card_dict{};

    Couper(uint32_t memory){
        bitmap_num = memory * 1024 * 8 / bitmap_size;
        raw = vector<uint32_t>(memory*1024*8/32);
        for(int i = 0; i < raw.size(); i++)
            raw[i] = 0;
        for(int i = 1; i <= bitmap_size; i++)
            card_dict[i] = bitmap_size * log(bitmap_size / static_cast<double>(i));
        card_dict[0] = card_dict[1];
    }

    uint32_t get_bitmap_1(uint32_t pos){
        using namespace metadata_1;
        bits_bias = pos * bitmap_size;
        uint32_pos =  bits_bias / 32;
        inner_bias = bits_bias % 32;
        uint32_t end_bit_idx = inner_bias + bitmap_size - 1;
        uint32_t res;
        if (end_bit_idx < 32) {
            res = raw[uint32_pos] >> inner_bias;
        } else {
            res = (raw[uint32_pos + 1] << (32 - inner_bias)) + (raw[uint32_pos] >> inner_bias);
        }
        res &= FULL_PAT;
        return res;
    }

    uint32_t get_bitmap_2(uint32_t pos){
        using namespace metadata_2;
        bits_bias = pos * bitmap_size;
        uint32_pos =  bits_bias / 32;
        inner_bias = bits_bias % 32;
        uint32_t end_bit_idx = inner_bias + bitmap_size - 1;
        uint32_t res;
        if (end_bit_idx < 32) {
            res = raw[uint32_pos] >> inner_bias;
        } else {
            res = (raw[uint32_pos + 1] << (32 - inner_bias)) + (raw[uint32_pos] >> inner_bias);
        }
        res &= FULL_PAT;
        return res;
    }

    bool check_flow_full(uint32_t index1, uint32_t index2){
        uint32_t bitmap1 = get_bitmap_1(index1);
        uint32_t bitmap2 = get_bitmap_2(index2);
        uint32_t bitmap_merged = bitmap1 & bitmap2;
        bitset<bitmap_size> bm(bitmap_merged);
        if (bm.count() < capacity)
            return false;
        else
            return true;
    }

    bool set_bit_1(uint32_t pos){
        using namespace metadata_1;
        uint32_t temp = inner_bias + pos;
        if(temp <= 31)
            raw[uint32_pos] |= (1<<temp);
        else{
            temp -= 32;
            raw[uint32_pos + 1] |= (1<<temp);
        }
        return false;
    }

    bool set_bit_2(uint32_t pos){
        using namespace metadata_2;
        uint32_t temp = inner_bias + pos;
        if(temp <= 31)
            raw[uint32_pos] |= (1<<temp);
        else{
            temp -= 32;
            raw[uint32_pos + 1] |= (1<<temp);
        }
        return false;
    }

    bool insert(uint32_t src, uint32_t dst) {
        uint32_t index1 = (hash1->run((const char *)&src, 4) * (uint64_t)bitmap_num) >> 32;
        uint32_t index2 = (hash2->run((const char *)&src, 4) * (uint64_t)bitmap_num) >> 32;
        if (check_flow_full(index1, index2))
            return true;
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t pos = (hash->run((const char *)&edge, 8) * (uint64_t)bitmap_size) >> 32;
        set_bit_1(pos);
        set_bit_2(pos);
        return false;
    }

    int query(uint32_t src, bool& flag){
        uint32_t index1 = (hash1->run((const char *)&src, 4) * (uint64_t)bitmap_num) >> 32;
        uint32_t index2 = (hash2->run((const char *)&src, 4) * (uint64_t)bitmap_num) >> 32;
        uint32_t bm1 = get_bitmap_1(index1);
        uint32_t bm2 = get_bitmap_2(index2);
        uint32_t bm_merged = bm1 & bm2;
        bitset<bitmap_size> bm_bits(bm_merged);
        size_t zeros_num = bitmap_size - bm_bits.count();
        if (bm_bits.count() < capacity)
        {
            flag = false;
            return (int)card_dict[zeros_num];
        }
        else
        {
            flag = true;
            return (int)card_dict[bitmap_size - capacity];
        }
    }

};
#endif //SPREADSKETCH_COUPER_H