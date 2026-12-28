#include <cassert>
#include "core/sound_ay8910.h"

static void TestSelection()
{
    TurboSound ay;
    ay.Write(1, 14);
    ay.Write(0, 0xff);
    ay.Write(1, 0xff);
    ay.Write(1, 14);
    ay.Write(0, 0xfe);
    ay.Write(1, 15);

    ay.Write(1, 0xfe);
    assert(ay.Read(1) == 14);
    assert(ay.Read(0) == 0xff);
    ay.Write(1, 0xff);
    assert(ay.Read(1) == 15);
    ay.Write(1, 14);
    assert(ay.Read(0) == 0xfe);

    ay.Reset();
    ay.Write(1, 8);
    ay.Write(1, 0xfe);
    assert(ay.Read(1) == 8);
    ay.Write(1, 0xff);
    assert(ay.Read(1) == 0);
}

static void TestMixAndReset()
{
    TurboSound ay;
    AYWrapper wrapper(ay);
    auto enableChannel = [&]() {
        ay.Write(1, 7);
        ay.Write(0, 0x3f);
        ay.Write(1, 8);
        ay.Write(0, 15);
    };

    enableChannel();
    assert(wrapper.Clock(14) == 1.0f / 3);
    ay.Write(1, 0xff);
    enableChannel();
    assert(wrapper.Clock(14) == 2.0f / 3);
    wrapper.Reset();
    assert(wrapper.Clock(1) == 0.0f);
    assert(wrapper.Clock(14) == 0.0f);
}

int main()
{
    TestSelection();
    TestMixAndReset();
}
