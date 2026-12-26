#include "two_fronts/mk1_scale.hpp"
#include "two_fronts/mk1_motion.hpp"
#include <cassert>
#include <vector>
using namespace devilution::two_fronts;
int main()
{
    static_assert(Mk1RenderWidth==64 && Mk1RenderHeight==80);
    // Two pixels: transparent, opaque palette index zero; preserve both.
    const uint8_t input[]={1,255,0};
    std::vector<uint8_t> output;
    assert(ScaleClxPixels(input,sizeof(input),2,1,2,output));
    const std::vector<uint8_t> expected={2,189,0,2,189,0};
    assert(output==expected);
    // Literal, fill, skip across a row and edge cases.
    const uint8_t mixed[]={254,12,15,189,200,2};
    output.clear(); assert(ScaleClxPixels(mixed,sizeof(mixed),3,2,2,output));
    std::vector<uint8_t> reencoded; assert(ScaleClxPixels(output.data(),output.size(),6,4,1,reencoded));
    assert(output==reencoded);
    const uint8_t malformed[]={255};
    assert(!ScaleClxPixels(malformed,sizeof(malformed),1,1,2,output));
    const uint8_t overflow[]={3};
    assert(!ScaleClxPixels(overflow,sizeof(overflow),2,1,2,output));
}
