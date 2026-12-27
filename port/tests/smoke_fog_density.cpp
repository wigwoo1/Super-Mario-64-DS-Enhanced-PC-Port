#include "ntr/fog.h"
#include <cstdio>
#include <cmath>
int main() {
    uint8_t table[32]{};
    for (unsigned i=0;i<32;++i) table[i]=static_cast<uint8_t>(i*4);
    table[31]=127;
    int failures=0;
    auto check=[&](float actual,float expected) {
        if (std::fabs(actual-expected)>0.001f) {
            std::fprintf(stderr,"fog density %g, expected %g\n",actual,expected);
            ++failures;
        }
    };
    check(ntr::fog_density(0,100,10,table),0);
    check(ntr::fog_density(101,100,10,table),0);
    check(ntr::fog_density(101.5f,100,10,table),2);
    check(ntr::fog_density(131.5f,100,10,table),124);
    check(ntr::fog_density(1000,100,10,table),128);
    check(ntr::fog_density(100,100,11,table),0);
    check(ntr::fog_density(101,100,15,table),128);
    table[0]=0x84;
    check(ntr::fog_density(0,0,0,table),4);
    return failures ? 1 : 0;
}
