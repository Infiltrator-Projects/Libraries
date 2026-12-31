// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtImageV1>(module, IDT_IMAGE, input);
    int calls = 0;
    auto data = reinterpret_cast<const uint8_t *>(input.data());
    Bytes output;
    auto dest = sink(output);
    assert(ops->decode(nullptr, &s, 16, 16, picture, &calls) == IDT_OK && calls == 1);
    assert(ops->decode(&stopped, &s, 16, 16, picture, &calls) == IDT_CANCELLED && calls == 1);
    const IdtPictureV1 pixel{sizeof(pixel), 1, 1, 1, 4, 4, data + prefix};
    assert(ops->encode(nullptr, &pixel, &dest) == IDT_OK && output == input);
}
