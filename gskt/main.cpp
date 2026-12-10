#include <iostream>
#include <unordered_map>
#include <unordered_set>

#include "gSktWithECF.h"
#include "gSktWithCouper.h"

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
    double tot_aae{}, tot_are{};

    // src_gSkt
    printf("gSkt:\n");
    auto src_gSkt = new gSkt<hash_num_init, meminkb_init>();

    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for (int i = 0; i < packet_num; ++i) {
        src_gSkt->insert(insert_data[i].first, insert_data[i].second);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("\t Throughput: %lf Mops\n",(double)(1000)*(double)(packet_num)/(double)delay);

    tot_aae = 0, tot_are = 0;
    for (const auto& itr: ground_truth) {
        int report_val = src_gSkt->query(itr.first);
        tot_aae += abs(report_val - (int)itr.second.size());
        tot_are += abs(report_val - (int)itr.second.size()) / (1.0 * (int)itr.second.size());
    }
    printf("\t AAE: %lf    ARE: %lf\n", tot_aae / (int)ground_truth.size(), tot_are / (int)ground_truth.size());
    delete src_gSkt;

    // ecf_gSkt
    printf("ECF_gSkt:\n");
    auto ecf_gSkt = new gSktWithECF<hash_num_init, meminkb_init, filter_memory_percent_ecf_init>(int(((meminkb_init*filter_memory_percent_ecf_init/100)*1024*8)/(ecf_bits*ecf_cols)),ecf_cols);

    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for (int i = 0; i < packet_num; ++i) {
        ecf_gSkt->insert(insert_data[i].first, insert_data[i].second);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("\t Throughput: %lf Mops\n",(double)(1000)*(double)(packet_num)/(double)delay);

    ecf_gSkt->pushNextLayer();
    int high = 0, low = 0;
    tot_aae = 0, tot_are = 0;
    for (const auto& itr: ground_truth) {
        int report_val = ecf_gSkt->query(itr.first);
        tot_aae += abs(report_val - (int)itr.second.size());
        tot_are += abs(report_val - (int)itr.second.size()) / (1.0 * (int)itr.second.size());
        if (report_val > (int)itr.second.size())
            high++;
        else if (report_val < (int)itr.second.size())
            low++;
    }
    printf("\t AAE: %lf    ARE: %lf\n", tot_aae / (int)ground_truth.size(), tot_are / (int)ground_truth.size());
    cout<<high<<" "<<low<<endl;
    delete ecf_gSkt;

    // couper_gSkt
    printf("Couper_gSkt:\n");
    auto couper_gSkt = new gSktWithCouper<hash_num_init, meminkb_init, filter_memory_percent_couper_init>();

    clock_gettime(CLOCK_MONOTONIC, &dtime1);
    for (int i = 0; i < packet_num; ++i) {
        couper_gSkt->insert(insert_data[i].first, insert_data[i].second);
    }
    clock_gettime(CLOCK_MONOTONIC, &dtime2);
    delay = (dtime2.tv_sec - dtime1.tv_sec) * 1000000000LL + (dtime2.tv_nsec - dtime1.tv_nsec);
    printf("\t Throughput: %lf Mops\n",(double)(1000)*(double)(packet_num)/(double)delay);

    tot_aae = 0, tot_are = 0;
    for (const auto& itr: ground_truth) {
        int report_val = couper_gSkt->query(itr.first);
        tot_aae += abs(report_val - (int)itr.second.size());
        tot_are += abs(report_val - (int)itr.second.size()) / (1.0 * (int)itr.second.size());
    }
    printf("\t AAE: %lf    ARE: %lf\n", tot_aae / (int)ground_truth.size(), tot_are / (int)ground_truth.size());
    delete couper_gSkt;
}

int main(){
    int packet_num = load_data();
    demo(packet_num);
    return 0;
}
