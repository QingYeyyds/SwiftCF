#include <iostream>
#include <unordered_map>
#include <unordered_set>

#include "SpreadSketchWithECF.h"
#include "SpreadSketchWithCouper.h"

using namespace std;

unordered_map<uint32_t, unordered_set<uint32_t>> ground_truth{};
vector<pair<uint32_t, uint32_t>> insert_data{};

int load_data() {
    FILE *pf = fopen(filename, "rb");
    if (!pf) {
        cerr << filename << " not found." << endl;
        exit(-1);
    }

    char src[4], dst[4];
    pair<uint32_t,uint32_t> temp{};
    int ret = 0;
    while (true) {
        size_t rsize;
        rsize = fread(src, 1, 4, pf);
        if(rsize != 4) break;
        rsize = fread(dst, 1, 4, pf);
        if(rsize != 4) break;
        temp.first = *(uint32_t *) src;
        temp.second = *(uint32_t *) dst;
        insert_data.push_back(temp);
        ground_truth[temp.first].insert(temp.second);
        ret++;
        if (ret == MAX_INSERT_PACKAGE){
            cout << "MAX_INSERT_PACKAGE" << endl;
            break;
        }
    }
    fclose(pf);

    printf("Total packets = %d\n", ret);
    printf("Distinct flow number = %zu\n", ground_truth.size());

    return ret;
}

void demo(int packet_num)
{
    timespec dtime1{}, dtime2{};
    long long delay{};

    vector<pair<uint32_t, int>> results{};
    double f1{}, precision{}, recall{}, aae{}, are{};
    int tp{}, cnt{};

    // src_SpreadSketch
    printf("SpreadSketch:\n");
    auto src_SpreadSketch = new SpreadSketch<hash_num_init, meminkb_init>();

    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for (int i = 0; i < packet_num; ++i) {
        src_SpreadSketch->insert(insert_data[i].first, insert_data[i].second);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("\t Throughput: %lf Mops\n",(double)(1000)*(double)(packet_num)/(double)delay);

    results.clear();
    src_SpreadSketch->get_heavy_hitters(threshold_init, results);

    f1 = 0, precision = 0, recall = 0, aae = 0, are = 0;
    tp = 0, cnt = 0;
    for (const auto& it : ground_truth) {
        int truth = (int)it.second.size();
        if(truth >= threshold_init) {
            cnt++;
            for(auto &result : results) {
                if(result.first == it.first) {
                    tp++;
                    aae += abs((int)result.second - truth);
                    are += 1.0*abs((int)result.second - truth)/truth;
                    break;
                }
            }
        }
    }
    precision = tp*1.0/(int)results.size();
    recall = tp*1.0/cnt;
    f1 = 2*precision*recall/(precision+recall);
    aae = aae/tp;
    are = are/tp;
    cout <<"\t Total " << cnt << " superspreaders, detect " << tp << endl;
    cout<<"\t F1: "<<f1<<"\t Precision: "<<precision<<"\t Recall: "<<recall<<"\t AAE: "<<aae<<"\t ARE: "<<are<<endl;
    delete src_SpreadSketch;

    // ecf_SpreadSketch
    printf("ECF_SpreadSketch:\n");
    auto ecf_SpreadSketch = new SpreadSketchWithECF<hash_num_init, meminkb_init, filter_memory_percent_ecf_init>(int(((meminkb_init*filter_memory_percent_ecf_init/100)*1024*8)/(ecf_bits*ecf_cols)),ecf_cols);

    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for (int i = 0; i < packet_num; ++i) {
        ecf_SpreadSketch->insert(insert_data[i].first, insert_data[i].second);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("\t Throughput: %lf Mops\n",(double)(1000)*(double)(packet_num)/(double)delay);

    ecf_SpreadSketch->pushNextLayer();

    results.clear();
    ecf_SpreadSketch->get_heavy_hitters(threshold_init, results);

    int high = 0, low = 0;
    for (const auto& it : ground_truth) {
        int truth = (int)it.second.size();
        for(auto &result : results) {
            if(result.first == it.first) {
                if (result.second > truth)
                    high++;
                else if (result.second < truth)
                    low++;
                break;
            }
        }
    }
    cout<<high<<" "<<low<<endl;

    f1 = 0, precision = 0, recall = 0, aae = 0, are = 0;
    tp = 0, cnt = 0;
    for (const auto& it : ground_truth) {
        int truth = (int)it.second.size();
        if(truth >= threshold_init) {
            cnt++;
            for(auto &result : results) {
                if(result.first == it.first) {
                    tp++;
                    aae += abs((int)result.second - truth);
                    are += 1.0*abs((int)result.second - truth)/truth;
                    break;
                }
            }
        }
    }
    precision = tp*1.0/(int)results.size();
    recall = tp*1.0/cnt;
    f1 = 2*precision*recall/(precision+recall);
    aae = aae/tp;
    are = are/tp;
    cout <<"\t Total " << cnt << " superspreaders, detect " << tp << endl;
    cout<<"\t F1: "<<f1<<"\t Precision: "<<precision<<"\t Recall: "<<recall<<"\t AAE: "<<aae<<"\t ARE: "<<are<<endl;
    delete ecf_SpreadSketch;

    // couper_SpreadSketch
    printf("Couper_SpreadSketch:\n");
    auto couper_SpreadSketch = new SpreadSketchWithCouper<hash_num_init, meminkb_init, filter_memory_percent_couper_init>();

    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for (int i = 0; i < packet_num; ++i) {
        couper_SpreadSketch->insert(insert_data[i].first, insert_data[i].second);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("\t Throughput: %lf Mops\n",(double)(1000)*(double)(packet_num)/(double)delay);

    results.clear();
    couper_SpreadSketch->get_heavy_hitters(threshold_init, results);

    f1 = 0, precision = 0, recall = 0, aae = 0, are = 0;
    tp = 0, cnt = 0;
    for (const auto& it : ground_truth) {
        int truth = (int)it.second.size();
        if(truth >= threshold_init) {
            cnt++;
            for(auto &result : results) {
                if(result.first == it.first) {
                    tp++;
                    aae += abs((int)result.second - truth);
                    are += 1.0*abs((int)result.second - truth)/truth;
                    break;
                }
            }
        }
    }
    precision = tp*1.0/(int)results.size();
    recall = tp*1.0/cnt;
    f1 = 2*precision*recall/(precision+recall);
    aae = aae/tp;
    are = are/tp;
    cout <<"\t Total " << cnt << " superspreaders, detect " << tp << endl;
    cout<<"\t F1: "<<f1<<"\t Precision: "<<precision<<"\t Recall: "<<recall<<"\t AAE: "<<aae<<"\t ARE: "<<are<<endl;
    delete couper_SpreadSketch;
}

int main(){
    int packet_num = load_data();
    demo(packet_num);
    return 0;
}
