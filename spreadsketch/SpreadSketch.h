#ifndef SPREADSKETCH_SPREADSKETCH_H
#define SPREADSKETCH_SPREADSKETCH_H

#include <valarray>
#include <vector>

#include "BOBHash32.h"
#include "param.h"

template <int hash_num, int meminkb>
class SpreadSketch
{
private:
    static constexpr int d = hash_num;
    static constexpr int w = meminkb * 1024 * 8 / (32 + 8 + hll_width * hll_bits) / d;

    uint32_t key[d][w]{};
    uint8_t level[d][w]{};
    uint8_t* ca_v[d][w]{};

    BOBHash32* hash[d+1]{};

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
    SpreadSketch(){
        for(int i=0; i<d; i++){
            for(int j=0; j<w; j++){
                ca_v[i][j] = new uint8_t[hll_width]{};
            }
        }

        for (int i = 0; i < d; i++)
            hash[i] = new BOBHash32(i + hash_seed1);
        hash[d] = new BOBHash32(hash_seed2);
    }

    void insert(uint32_t src, uint32_t dst){
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash[d]->run((const char *)&edge, 8);
        uint32_t pos = ((hashval * ((uint64_t)hll_width)) >> 32);
        uint8_t tmplevel = loghash(hashval);

        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            ca_v[i][index][pos] = max(ca_v[i][index][pos],tmplevel);
            if(tmplevel > level[i][index]){
                key[i][index] = src;
                level[i][index] = tmplevel;
            }
        }
    }

    void insert_ecf(){
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash[i]->run((const char *)&key_evict, 4) * (uint64_t)w) >> 32;
            uint8_t tmplevel{};
            for(int j=0; j<hll_width; j++) {
                ca_v[i][index][j] = max(ca_v[i][index][j], value_evict[j]);
                tmplevel = max(tmplevel, value_evict[j]);
            }
            if(tmplevel > level[i][index]){
                key[i][index] = key_evict;
                level[i][index] = tmplevel;
            }
        }

    }

    int query(uint32_t src) {
        int val = 1<<30;
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            val = min(val, (int)estimate(ca_v[i][index]));
        }
        return val;
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results){
        results.clear();

        unordered_set<uint32_t> reset{};
        for (int i = 0; i < d; i++) {
            for (int j = 0; j < w; j++) {
                int est = estimate(ca_v[i][j]);
                if (est >= threshold) {
                    reset.insert(key[i][j]);
                }
            }
        }

        for (const auto& it : reset) {
            int degree = query(it);
            if (degree >= threshold) {
                pair<uint32_t, int> node{};
                node.first = it;
                node.second = degree;
                results.push_back(node);
            }
        }
    }

};

#endif //SPREADSKETCH_SPREADSKETCH_H