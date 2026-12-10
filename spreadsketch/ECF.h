#ifndef SPREADSKETCH_ECF_H
#define SPREADSKETCH_ECF_H

#include <cstring>
#include "SpreadSketch.h"

class Bucket
{
public:
    uint8_t* time{};
    uint32_t* key{};
    uint8_t** ca_v{};
    uint32_t* vote{};

    Bucket() = default;

    Bucket(int cols){
        time = new uint8_t[cols]{};
        fill(time, time + cols, cols - 1);
        key = new uint32_t[cols]{};
        ca_v = new uint8_t*[cols]{};
        for(int i=0; i<cols; i++)
            ca_v[i] = new uint8_t[hll_width]{};
        vote = new uint32_t[cols]{};
    }
};

class ECF
{
public:
    Bucket* buc{};
    int bucket_num{}, cols{};
    BOBHash32* hash1 = new BOBHash32(hash_seed1);
    BOBHash32* hash2 = new BOBHash32(hash_seed2);

    ECF() = default;

    ECF(int bucket_num_temp, int cols_temp){
        bucket_num = bucket_num_temp;
        cols = cols_temp;
        buc = new Bucket[bucket_num]{};
        for (int i = 0; i < bucket_num; i++)
            buc[i] = Bucket(cols);
    }

    static uint8_t loghash(uint32_t p) {
        uint8_t ret = 0;
        while ((p&0x00000001) == 1) {
            p >>= 1;
            ret++;
        }
        return min(ret+1, thre);
    }

    bool insert(uint32_t src, uint32_t dst){
        uint64_t edge = src;
        edge = (edge << 32) | dst;
        uint32_t hashval = hash2->run((const char *)&edge, 8);
        uint32_t pos = (hashval * (uint64_t)hll_width) >> 32;
        uint8_t tmplevel = loghash(hashval);

        uint32_t index = (hash1->run((const char *)&src, 4) * (uint64_t)bucket_num) >> 32;
        auto &B1 = buc[index];
        for (int i = 0; i < cols; i++){
            if (B1.key[i] == src){
                uint8_t* temp = B1.ca_v[i];
                if(temp[pos] < tmplevel){
                    B1.time[i] = 0;
                    B1.vote[i] += tmplevel - temp[pos];
                    temp[pos] = tmplevel;
                }
                return false;
            }
        }

        int pos_evict = -1;
        while(pos_evict == -1){
            for (int i = 0; i < cols; ++i){
                if (B1.time[i] == cols - 1){
                    pos_evict = i;
                    break;
                }
            }
            if(pos_evict == -1){
                for (int i = 0; i < cols; ++i)
                    ++B1.time[i];
            }
        }

        bool flag = false;
        if(B1.vote[pos_evict] >= ecf_threshold){
            flag = true;
            key_evict = B1.key[pos_evict];
            memcpy(value_evict, B1.ca_v[pos_evict], sizeof(uint8_t) * hll_width);
        }

        B1.time[pos_evict] = cols - 2;
        B1.key[pos_evict] = src;
        memset(B1.ca_v[pos_evict], 0, sizeof(uint8_t) * hll_width);
        B1.ca_v[pos_evict][pos] = tmplevel;
        B1.vote[pos_evict] = tmplevel;
        return flag;
    }

};
#endif //SPREADSKETCH_ECF_H