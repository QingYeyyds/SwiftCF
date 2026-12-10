#ifndef COUPER_LAYER2_H
#define COUPER_LAYER2_H

#include <valarray>
#include <vector>

#include "BOBHash32.h"
#include "param.h"

template <int meminkb, int capacity>
class Layer2{
private:
    static constexpr int d = 2;
    static constexpr int w = meminkb * 1024 * 8 / (hll_width * hll_bits + 32);

    struct {
        uint8_t* ca_v{};
        uint32_t digest{};
    } hll[w];

    struct {
        uint32_t key{};
        uint32_t digest{};
    } hash_table[capacity];

    BOBHash32* hash1[d+1]{};
    BOBHash32* hash2[d]{};

    double alpha = 0.7213*hll_width*hll_width/(1+1.079/hll_width);

    static uint8_t loghash(uint32_t p) {
        uint8_t ret = 0;
        while ((p&0x00000001) == 1) {
            p >>= 1;
            ret++;
        }
        return min(ret+1, thre);
    }

    int estimate(const uint8_t* ca_v_temp) const{
        double res = 0;
        int zeros = 0;
        for (int i = 0; i < hll_width; i++) {
            res += 1.0/int((uint64_t)1 << ca_v_temp[i]);
            zeros = ca_v_temp[i] == 0 ? zeros+1 : zeros;
        }
        double E = alpha/res;
        if(E <= 2.5 * hll_width)
            E = hll_width * log(hll_width*1.0/zeros);
        return (int)E;
    }

public:
    Layer2(){
        for(int i=0; i<w; i++)
            hll[i].ca_v = new uint8_t[hll_width]{};

        for (int i = 0; i < d; i++) {
            hash1[i] = new BOBHash32(i + hash_seed1);
            hash2[i] = new BOBHash32(i + 100 + hash_seed1);
        }
        hash1[d] = new BOBHash32(hash_seed2);
    }

    void insert(uint32_t src, uint32_t dst){
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash1[d]->run((const char *)&edge, 8);
        uint32_t pos = (hashval * (uint64_t)hll_width) >> 32;
        uint8_t tmplevel = loghash(hashval);

        uint32_t max_digest = 0;
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash1[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            if (hll[index].ca_v[pos] < tmplevel) {
                hll[index].digest += tmplevel - hll[index].ca_v[pos];
                hll[index].ca_v[pos] = tmplevel;
                max_digest = max(max_digest, hll[index].digest);
            }
        }

        if (max_digest > 0){
            insert_hashtab(src, max_digest);
        }
    }

    void insert_ecf(){
        uint32_t max_digest = 0;
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash1[i]->run((const char *)&key_evict, 4) * (uint64_t)w) >> 32;
            for (int j = 0; j < hll_width; j++) {
                if (hll[index].ca_v[j] < value_evict[j]) {
                    hll[index].digest += value_evict[j] - hll[index].ca_v[j];
                    hll[index].ca_v[j] = value_evict[j];
                    max_digest = max(max_digest, hll[index].digest);
                }
            }
        }

        if (max_digest > 0){
            insert_hashtab(key_evict, max_digest);
        }
    }

    void insert_hashtab(uint32_t src, uint32_t max_digest){
        uint32_t index1 = (hash2[0]->run((const char *)&src, 4) * (uint64_t)capacity) >> 32;
        uint32_t index2 = (hash2[1]->run((const char *)&src, 4) * (uint64_t)capacity) >> 32;
        if(hash_table[index1].key == 0 || hash_table[index1].key == src){
            hash_table[index1].key = src;
            hash_table[index1].digest = max_digest;
            return;
        }
        if(hash_table[index2].key == 0 || hash_table[index2].key == src){
            hash_table[index2].key = src;
            hash_table[index2].digest = max_digest;
            return;
        }

        uint32_t tmp1 = hash_table[index1].digest;
        uint32_t tmp2 = hash_table[index2].digest;
        if(tmp1 > tmp2){
            if(max_digest >= tmp2){
                hash_table[index2].key = src;
                hash_table[index2].digest = max_digest;
            }
        }
        else {
            if(max_digest >= tmp1){
                hash_table[index1].key = src;
                hash_table[index1].digest = max_digest;
            }
        }
    }

    int query(uint32_t src) {
        auto* temp = new uint8_t[hll_width]{};
        fill(temp, temp+hll_width, thre);
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash1[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            for (int j = 0; j < hll_width; j++)
                temp[j] = min(temp[j], hll[index].ca_v[j]);
        }
        return estimate(temp);
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results){
        results.clear();

        int val{};
        for (int i = 0; i < capacity; i++) {
            val = query(hash_table[i].key);
            if (val >= threshold)
                results.emplace_back(make_pair(hash_table[i].key, val));
        }
    }

};

#endif //COUPER_LAYER2_H