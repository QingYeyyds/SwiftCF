#ifndef GSKT_HEAP_GSKT_H
#define GSKT_HEAP_GSKT_H

#include <valarray>
#include <vector>

#include "BOBHash32.h"
#include "param.h"

template <int hash_num, int meminkb, int capacity>
class gSkt
{
private:
    static constexpr int d = hash_num;
    static constexpr int w = meminkb * 1024 * 8 / (hll_width * hll_bits) / d;

    uint8_t* ca_v[d][w]{};
    BOBHash32* hash[d+1]{};

    int heap_element_num = 0;
    // card, key
    typedef pair <int, uint32_t> VK;
    VK heap[capacity]{};
    // key, index
    unordered_map<uint32_t, uint32_t> ht{};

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

    // heap
    void heap_adjust_down(int i) {
        while (i < heap_element_num / 2) {
            int l_child = 2 * i + 1;
            int r_child = 2 * i + 2;
            int larger_one = i;
            if (l_child < heap_element_num && heap[l_child] < heap[larger_one]) {
                larger_one = l_child;
            }
            if (r_child < heap_element_num && heap[r_child] < heap[larger_one]) {
                larger_one = r_child;
            }
            if (larger_one != i) {
                swap(heap[i], heap[larger_one]);
                swap(ht[heap[i].second], ht[heap[larger_one].second]);
                heap_adjust_down(larger_one);
            } else {
                break;
            }
        }
    }

    void heap_adjust_up(int i) {
        while (i > 1) {
            int parent = (i - 1) / 2;
            if (heap[parent] <= heap[i]) {
                break;
            }
            swap(heap[i], heap[parent]);
            swap(ht[heap[i].second], ht[heap[parent].second]);
            i = parent;
        }
    }

public:
    gSkt()
    {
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

        int card = 1<<30;
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash[i]->run((const char *)&src, 4) * (uint64_t)w) >> 32;
            ca_v[i][index][pos] = max(ca_v[i][index][pos],tmplevel);
            card = min(card, estimate(ca_v[i][index]));
        }

        if (ht.find(src) != ht.end()) {
            heap[ht[src]].first = card;
            heap_adjust_down(ht[src]);
        } else if (heap_element_num < capacity) {
            heap[heap_element_num].second = src;
            heap[heap_element_num].first = card;
            ht[src] = heap_element_num++;
            heap_adjust_up(heap_element_num - 1);
        } else if (card > heap[0].first) {
            VK & kv = heap[0];
            ht.erase(kv.second);
            kv.second = src;
            kv.first = card;
            ht[src] = 0;
            heap_adjust_down(0);
        }
    }

    void insert_ecf()
    {
        int card = 1<<30;
        uint32_t index{};
        for (int i = 0; i < d; i++) {
            index = (hash[i]->run((const char *)&key_evict, 4) * (uint64_t)w) >> 32;
            for(int j=0; j<hll_width; j++)
                ca_v[i][index][j] = max(ca_v[i][index][j], value_evict[j]);
            card = min(card, estimate(ca_v[i][index]));
        }

        uint32_t src = key_evict;
        if (ht.find(src) != ht.end()) {
            heap[ht[src]].first = card;
            heap_adjust_down(ht[src]);
        } else if (heap_element_num < capacity) {
            heap[heap_element_num].second = src;
            heap[heap_element_num].first = card;
            ht[src] = heap_element_num++;
            heap_adjust_up(heap_element_num - 1);
        } else if (card > heap[0].first) {
            VK & kv = heap[0];
            ht.erase(kv.second);
            kv.second = src;
            kv.first = card;
            ht[src] = 0;
            heap_adjust_down(0);
        }
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results)
    {
        results.clear();

        for (int i = 0; i < capacity; i++) {
            if (heap[i].first >= threshold)
                results.emplace_back(make_pair(heap[i].second, heap[i].first));
        }
    }

};
#endif //GSKT_HEAP_GSKT_H