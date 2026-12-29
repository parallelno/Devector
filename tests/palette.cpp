#include <cassert>
#include <filesystem>
#include <fstream>
#include "core/hardware.h"
#include "utils/utils.h"

using namespace dev;

// Run from the repository root with the test executable in the build directory.
int main()
{
    std::ifstream file("rom/timing_tests/kittham1.rom", std::ios::binary);
    assert(file);
    std::vector<uint8_t> rom(std::istreambuf_iterator<char>(file), {});
    const std::string disk = "palette-test.disk";
    const auto path = GetExecutableDir() + disk;
    if (std::filesystem::exists(path)) {
        throw std::runtime_error("Test RAM disk already exists: " + path);
    }
    {
        auto memory = std::make_unique<Memory>("../resources/boot/boot.bin", disk, true);
        memory->Init();
        memory->Restart();
        memory->SetRam(0x100, rom);
        Keyboard keyboard;
        TimerI8253 timer;
        TurboSound ay;
        auto fdc = std::make_unique<Fdc1793>();
        IO io(keyboard, *memory, timer, ay, *fdc);
        auto display = std::make_unique<Display>(*memory, io);
        CpuI8080 cpu(*memory,
            [&](uint8_t port) { return io.PortIn(port); },
            [&](uint8_t port, uint8_t value) { io.PortOut(port, value); });

        while (display->GetFrameNum() < 100) {
            memory->DebugInit();
            do {
                display->Rasterize();
                cpu.ExecuteMachineCycle(display->IsIRQ());
            } while (!cpu.IsInstructionExecuted());
        }

        const auto& frame = *display->GetFrame(true);
        const int right = Display::BORDER_TOP * Display::FRAME_W + Display::BORDER_LEFT + Display::ACTIVE_AREA_W;
        for (int x = 0; x < 40; ++x) {
            assert(frame[right + x] == Display::VectorColorToArgb(0));
        }
        assert(frame[right + 40] == Display::VectorColorToArgb(0xae));

        // The final black palette write must target the border, not the picture.
        const int last = right + (Display::ACTIVE_AREA_H - 1) * Display::FRAME_W;
        assert(frame[last - 12] == Display::VectorColorToArgb(4));
        assert(frame[last - 6] == Display::VectorColorToArgb(4));
    }
    std::filesystem::remove(path);
}
