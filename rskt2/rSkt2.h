#ifndef RSKT2_RSKT2_H
#define RSKT2_RSKT2_H

#include <valarray>

#include "BOBHash32.h"
#include "param.h"

template <int meminkb>
class rSkt2
{
private:
    static constexpr int w = meminkb / 2 * 1024 * 8 / (hll_width * hll_bits);

    uint8_t* ca_v[w]{};
    uint8_t* ca_nv[w]{};

    BOBHash32* hash{};
    BOBHash32* hash_index{};

    BOBHash32* hash128[4]{};
    uint64_t hash_res[2]{};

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

    void str_hash128(uint32_t src){
        hash_res[0] = hash128[0]->run((const char *)&src, 4);
        hash_res[0] = (hash_res[0] << 32) | hash128[1]->run((const char *)&src, 4);
        hash_res[1] = hash128[2]->run((const char *)&src, 4);
        hash_res[1] = (hash_res[1] << 32) | hash128[3]->run((const char *)&src, 4);
    }

    uint32_t getbit(uint32_t pos){
        uint32_t retbit;
        if(pos < 64)
            retbit = (hash_res[0] & ( static_cast<uint64_t>(1) << (64 - pos - 1) ) ) == 0 ? 0 : 1;
        else
            retbit = (hash_res[1] & ( static_cast<uint64_t>(1) << (128 - pos - 1) ) ) == 0 ? 0 : 1;
        return retbit;
    }

public:
    rSkt2()
    {
        for(int i=0; i<w; i++){
            ca_v[i] = new uint8_t[hll_width]{};
            ca_nv[i] = new uint8_t[hll_width]{};
        }

        for (int i = 0; i < 4; i++)
            hash128[i] = new BOBHash32(i + hash_seed1);
        hash_index = new BOBHash32(100 + hash_seed1);
        hash = new BOBHash32(hash_seed2);
    }

    void insert(uint32_t src, uint32_t dst)
    {
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash->run((const char *)&edge, 8);
        uint32_t pos = ((hashval * ((uint64_t)hll_width)) >> 32);
        uint8_t tmplevel = loghash(hashval);

        uint32_t index = (hash_index->run((const char *)&src, 4) * (uint64_t)w) >> 32;
        str_hash128(src);
        if(getbit(pos))
            ca_v[index][pos] = max(ca_v[index][pos],tmplevel);
        else
            ca_nv[index][pos] = max(ca_nv[index][pos],tmplevel);
    }

    void insert_ecf()
    {
        uint32_t index = (hash_index->run((const char *)&key_evict, 4) * (uint64_t)w) >> 32;
        str_hash128(key_evict);
        for (int i = 0; i < hll_width; i++) {
            if(getbit(i))
                ca_v[index][i] = max(ca_v[index][i], value_evict[i]);
            else
                ca_nv[index][i] = max(ca_nv[index][i], value_evict[i]);
        }
    }

    int query(uint32_t src) {
        auto* temp1 = new uint8_t[hll_width]{};
        auto* temp2 = new uint8_t[hll_width]{};
        uint32_t index = (hash_index->run((const char *)&src, 4) * (uint64_t)w) >> 32;
        str_hash128(src);
        for(uint32_t j=0; j<hll_width; j++){
            if (getbit(j))
            {
                temp1[j] = ca_v[index][j];
                temp2[j] = ca_nv[index][j];
            }
            else
            {
                temp1[j] = ca_nv[index][j];
                temp2[j] = ca_v[index][j];
            }
        }
        return max(estimate(temp1) - estimate(temp2), 0);
    }

};

#endif //RSKT2_RSKT2_H