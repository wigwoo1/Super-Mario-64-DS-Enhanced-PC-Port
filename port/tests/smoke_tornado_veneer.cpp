// Compile the very same generated material veneer used by the game. Its
// recovered one-argument C transcription loses two live ARM registers.
#include <cstdio>
extern "C" {
#include "tornado_veneer.inc"
}

static void *received_self;
static unsigned received_value;
static int received_index;
void func_0204605c(void *self, unsigned value, int index)
{
    received_self=self;
    received_value=value;
    received_index=index;
}

int main()
{
    unsigned char model[16]{};
    const int indices[] = {0,1,-1,27};
    for(const int index : indices) {
        func_02016aac(model,0x16,index);
        if(received_self!=model+8 || received_value!=0x16 || received_index!=index) {
            std::fputs("Tornado material veneer lost its model offset/value/index\n",stderr);
            return 1;
        }
    }
    func_02016aac(model,0x3f,2);
    if(received_value!=0x3f || received_index!=2)return 1;
    std::puts("PASS: original Tornado material veneer preserves all three arguments");
    return 0;
}
