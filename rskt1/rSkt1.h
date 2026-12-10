#ifndef RSKT1_RSKT1_H
#define RSKT1_RSKT1_H

#include <valarray>

#include "BOBHash32.h"
#include "param.h"

template <int hash_num, int meminkb>
class rSkt1
{
private:
    static constexpr int d = hash_num;
    static constexpr int w = meminkb / 2 * 1024 * 8 / (hll_width * hll_bits) / d;

    uint8_t* ca_v[d][w]{};
    uint8_t* ca_nv[d][w]{};

    BOBHash32* hash{};
    BOBHash32* hash1[d]{};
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
    rSkt1(){
        for(int i=0; i<d; i++){
            for(int j=0; j<w; j++){
                ca_v[i][j] = new uint8_t[hll_width]{};
                ca_nv[i][j] = new uint8_t[hll_width]{};
            }
        }

        for (int i = 0; i < d; i++){
            hash1[i] = new BOBHash32(i + hash_seed1);
            hash2[i] = new BOBHash32(i + 100 + hash_seed1);
        }
        hash = new BOBHash32(hash_seed2);
    }

    void insert(uint32_t src, uint32_t dst){
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash->run((const char *)&edge, 8);
        uint32_t pos = ((hashval * ((uint64_t)hll_width)) >> 32);
        uint8_t tmplevel = loghash(hashval);

        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash1[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            if (hash2[i]->run((const char *)&src, 4) & 1)
                ca_v[i][index][pos] = max(ca_v[i][index][pos],tmplevel);
            else
                ca_nv[i][index][pos] = max(ca_nv[i][index][pos],tmplevel);
        }
    }

    void insert_ecf(){
        uint8_t* temp{};
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash1[i]->run((const char *)&key_evict, 4) * (uint64_t)w) >> 32;
            if (hash2[i]->run((const char *)&key_evict, 4) & 1)
                temp = ca_v[i][index];
            else
                temp = ca_nv[i][index];
            for(int j=0; j<hll_width; j++)
                temp[j] = max(temp[j], value_evict[j]);
        }
    }

    int query(uint32_t src) {
        int ca_v_val_res{}, ca_nv_val_res{}, x{};
        int val = 1<<30;
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash1[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            int ca_v_val = estimate(ca_v[i][index]);
            int ca_nv_val = estimate(ca_nv[i][index]);
            if(val > ca_v_val + ca_nv_val){
                val = ca_v_val + ca_nv_val;
                x = i;
                ca_v_val_res = ca_v_val;
                ca_nv_val_res = ca_nv_val;
            }
        }

        if(hash2[x]->run((const char *)&src, 4) & 1)
            val = ca_v_val_res - ca_nv_val_res;
        else
            val = ca_nv_val_res - ca_v_val_res;
        return max(val,0);
    }

};

#endif //RSKT1_RSKT1_H