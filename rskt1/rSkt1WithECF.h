#ifndef RSKT1_RSKT1WITHECF_H
#define RSKT1_RSKT1WITHECF_H

#include "ECF.h"

template <int hash_num, int meminkb, int filter_memory_percent>
class rSkt1WithECF
{
public:
    ECF ecf;
    rSkt1<hash_num,int(meminkb * (100 - filter_memory_percent) / 100)> src_rSkt1;

    rSkt1WithECF(int bucket_num,int cols){
        ecf = ECF(bucket_num,cols);
    }

    void insert(uint32_t src, uint32_t dst){
        if(ecf.insert(src,dst))
            src_rSkt1.insert_ecf();
    }

    void pushNextLayer(){
        for(int i=0; i<ecf.bucket_num; i++){
            for(int j=0; j<ecf.cols; j++){
                if(ecf.buc[i].vote[j] >= ecf_threshold){
                    key_evict = ecf.buc[i].key[j];
                    memcpy(value_evict, ecf.buc[i].ca_v[j], sizeof(uint8_t) * hll_width);
                    src_rSkt1.insert_ecf();
                }
            }
        }
    }

    int query(uint32_t src){
        return src_rSkt1.query(src);
    }

};

#endif //RSKT1_RSKT1WITHECF_H