#include <cassert>
#include <memory>
#include "core/fdc_wd1793.h"

int main()
{
    using Port = dev::Fdc1793::Port;
    auto fdc = std::make_unique<dev::Fdc1793>();
    fdc->Mount(0, std::vector<uint8_t>(FDD_SIZE), "test");
    fdc->Write(Port::SYSTEM, 0x04);
    fdc->Write(Port::DATA, 3);
    fdc->Write(Port::COMMAND, 0x10);

    // card.fdd waits for BUSY or an error, then waits for BUSY to clear.
    assert((fdc->Read(Port::STATUS) & 0x99) == 1);
    assert((fdc->Read(Port::STATUS) & 0x99) == 0);
    assert(fdc->Read(Port::TRACK) == 3);

    fdc->Write(Port::COMMAND, 0x00);
    fdc->Write(Port::COMMAND, 0xd0);
    assert((fdc->Read(Port::STATUS) & 1) == 0);

    // A data transfer stays busy across status polls until the last byte.
    fdc->Write(Port::SECTOR, 1);
    fdc->Write(Port::COMMAND, 0x80);
    assert((fdc->Read(Port::STATUS) & 3) == 3);
    assert((fdc->Read(Port::STATUS) & 3) == 3);
    for (int i = 0; i < FDD_SECTOR_LEN; ++i) {
        fdc->Read(Port::DATA);
    }
    assert((fdc->Read(Port::STATUS) & 3) == 0);
}
