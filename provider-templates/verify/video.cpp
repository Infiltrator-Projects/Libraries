// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtVideoV1>(module, IDT_VIDEO, input);
    int calls = 0;
    auto frame = [](void *arg, const IdtFrameV1 *f) {
        assert(f->time_us == 0 && f->duration_us == 1000000);
        return picture(arg, &f->picture);
    };
    assert(ops->frame(nullptr, &s, 1, 1, 1, frame, &calls) == IDT_OK && calls == 1);
    assert(ops->frame(nullptr, &s, 1000000, 1, 1, frame, &calls) == IDT_DONE && calls == 1);
    assert(!ops->encode);
}
