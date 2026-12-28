// SPDX-License-Identifier: GPL-3.0-only
#undef NDEBUG
#include <cassert>
#include <limits>
#include "settings.hpp"
using namespace community;
int main() {
    State s;
    assert(!s.active());
    s.enabled=true;
    assert(!s.active());
    s.values=dusk;
    assert(s.active());
    s.compare=true;
    assert(!s.active());
    s.compare=false;
    assert(s.active() && s.values==dusk);
    s.values={-20,-200,201,1000,500};
    s.normalize();
    assert((s.values==Look{50,0,100,160,140}));
    Crosshair c;
    c.off_x=-15; c.dot=true; c.rgb=0x0099AA;
    for (int shape=0;shape<CS_COUNT;shape++) {
        c.style=shape;
        for(int size=1; size<=40; size++) {
            c.size=float(size);
            auto encoded=encode_crosshair(c);
            assert(decode_crosshair(encoded)==c);
            assert(!decode_crosshair(encoded+";0"));
            assert(!decode_crosshair("junk"+encoded));
            assert(!decode_crosshair(encoded+"noise"));
        }
    }
    assert(!decode_crosshair(""));
    assert(!decode_crosshair("YSTX1;2;3"));
    assert(!decode_crosshair("YSTX1;2;8;4;3;100;2;ZZZZZZ;1;4;0;0"));
    assert(!decode_crosshair("YSTX1;2;8;4;3;100;2;00FFAA;2;4;0;0"));
    assert(!decode_crosshair("YSTX1;2;2147483648;4;3;100;2;00FFAA;0;4;0;0"));
    assert(!decode_crosshair(std::string(2048,'x')));
    auto clipped=decode_crosshair("YSTX1;2;80;4;3;100;2;00FFAA;0;4;-220;105");
    assert(clipped && clipped->size==40 && clipped->off_x==-100 && clipped->off_y==100);
    c.size=std::numeric_limits<float>::quiet_NaN();
    c.clamp();
    assert(c==Crosshair{});
}
