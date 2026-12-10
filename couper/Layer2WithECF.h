#ifndef COUPER_LAYER2WITHECF_H
#define COUPER_LAYER2WITHECF_H

#include "ECF.h"

template <int meminkb, int filter_memory_percent, int capacity>
class Layer2WithECF
{
public:
    ECF ecf;
    Layer2<int(meminkb * (100 - filter_memory_percent) / 100), capacity> src_layer2;

    Layer2WithECF(int bucket_num,int cols){
        ecf = ECF(bucket_num,cols);
    }

    void insert(uint32_t src, uint32_t dst){
        if(ecf.insert(src,dst))
            src_layer2.insert_ecf();
    }

    void pushNextLayer(){
        for(int i=0; i<ecf.bucket_num; i++){
            for(int j=0; j<ecf.cols; j++){
                if(ecf.buc[i].vote[j] >= ecf_threshold){
                    key_evict = ecf.buc[i].key[j];
                    memcpy(value_evict, ecf.buc[i].ca_v[j], sizeof(uint8_t) * hll_width);
                    src_layer2.insert_ecf();
                }
            }
        }
    }

    void get_heavy_hitters(int threshold, vector<pair<uint32_t, int> >& results){
        return src_layer2.get_heavy_hitters(threshold, results);
    }

};

#endif //COUPER_LAYER2WITHECF_H