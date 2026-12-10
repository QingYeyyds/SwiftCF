#ifndef RSKT1_RSKT1WITHCOUPER_H
#define RSKT1_RSKT1WITHCOUPER_H

#include "Couper.h"

template <int hash_num, int meminkb, int filter_memory_percent>
class rSkt1WithCouper
{
public:
    Couper couper = Couper(int(meminkb * filter_memory_percent / 100));
    rSkt1<hash_num,int(meminkb * (100 - filter_memory_percent) / 100)> src_rSkt1;

    rSkt1WithCouper() = default;

    void insert(uint32_t src, uint32_t dst){
        if(couper.insert(src,dst))
            src_rSkt1.insert(src, dst);
    }

    int query(uint32_t src){
        bool flag{};
        int res = couper.query(src, flag);
        if(flag)
            res += src_rSkt1.query(src);
        return res;
    }

};

#endif //RSKT1_RSKT1WITHCOUPER_H
