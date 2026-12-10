#ifndef COUPER_LAYER2WITHCOUPER_H
#define COUPER_LAYER2WITHCOUPER_H

#include "Couper.h"

template <int meminkb, int filter_memory_percent, int capacity>
class Layer2WithCouper
{
public:
    Couper couper = Couper(int(meminkb * filter_memory_percent / 100));
    Layer2<int(meminkb * (100 - filter_memory_percent) / 100), capacity> src_layer2;

    Layer2WithCouper() = default;

    void insert(uint32_t src, uint32_t dst){
        if(couper.insert(src,dst))
            src_layer2.insert(src, dst);
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results){
        return src_layer2.get_heavy_hitters(threshold, results);
    }

};

#endif //COUPER_LAYER2WITHCOUPER_H
