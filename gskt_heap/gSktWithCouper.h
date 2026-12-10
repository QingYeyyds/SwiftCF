#ifndef GSKT_HEAP_GSKTWITHCOUPER_H
#define GSKT_HEAP_GSKTWITHCOUPER_H

#include "Couper.h"

template <int hash_num, int meminkb, int filter_memory_percent, int capacity>
class gSktWithCouper
{
public:
    Couper couper = Couper(int(meminkb * filter_memory_percent / 100));
    gSkt<hash_num,int(meminkb * (100 - filter_memory_percent) / 100), capacity> src_gSkt;

    gSktWithCouper() = default;

    void insert(uint32_t src, uint32_t dst){
        if(couper.insert(src,dst))
            src_gSkt.insert(src, dst);
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results){
        return src_gSkt.get_heavy_hitters(threshold, results);
    }

};
#endif //GSKT_HEAP_GSKTWITHCOUPER_H