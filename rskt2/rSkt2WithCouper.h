#ifndef RSKT2_RSKT2WITHCOUPER_H
#define RSKT2_RSKT2WITHCOUPER_H

#include "Couper.h"

template <int meminkb, int filter_memory_percent>
class rSkt2WithCouper
{
public:
    Couper couper = Couper(int(meminkb * filter_memory_percent / 100));
    rSkt2<int(meminkb * (100 - filter_memory_percent) / 100)> src_rSkt2;

    rSkt2WithCouper() = default;

    void insert(uint32_t src, uint32_t dst){
        if(couper.insert(src,dst))
            src_rSkt2.insert(src, dst);
    }

    int query(uint32_t src){
        bool flag{};
        int res = couper.query(src, flag);
        if(flag)
            res += src_rSkt2.query(src);
        return res;
    }

};

#endif //RSKT2_RSKT2WITHCOUPER_H