#ifndef GSKT_GSKTWITHCOUPER_H
#define GSKT_GSKTWITHCOUPER_H

#include "Couper.h"

template <int hash_num, int meminkb, int filter_memory_percent>
class gSktWithCouper
{
public:
    Couper couper = Couper(int(meminkb * filter_memory_percent / 100));
    gSkt<hash_num,int(meminkb * (100 - filter_memory_percent) / 100)> src_gSkt;

    gSktWithCouper() = default;

    void insert(uint32_t src, uint32_t dst){
        if(couper.insert(src,dst))
            src_gSkt.insert(src, dst);
    }

    int query(uint32_t src){
        bool flag{};
        int res = couper.query(src, flag);
        if(flag)
            res += src_gSkt.query(src);
        return res;
    }

};
#endif //GSKT_GSKTWITHCOUPER_H