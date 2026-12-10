#ifndef SPREADSKETCH_SPREADSKETCHWITHCOUPER_H
#define SPREADSKETCH_SPREADSKETCHWITHCOUPER_H

#include "Couper.h"

template <int hash_num, int meminkb, int filter_memory_percent>
class SpreadSketchWithCouper
{
public:
    Couper couper = Couper(int(meminkb * filter_memory_percent / 100));
    SpreadSketch<hash_num,int(meminkb * (100 - filter_memory_percent) / 100)> src_SpreadSketch;

    SpreadSketchWithCouper() = default;

    void insert(uint32_t src, uint32_t dst){
        if(couper.insert(src,dst))
            src_SpreadSketch.insert(src, dst);
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results){
        return src_SpreadSketch.get_heavy_hitters(threshold, results);
    }

};

#endif //SPREADSKETCH_SPREADSKETCHWITHCOUPER_H
