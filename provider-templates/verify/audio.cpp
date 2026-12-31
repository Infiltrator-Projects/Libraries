// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtAudioV1>(module, IDT_AUDIO, input);
    int calls = 0;
    auto audio = [](void *arg, const IdtSoundV1 *v) {
        assert(v->first_frame == 1 && v->frames == 2 && v->channels == 1 && v->rate_hz == 8000);
        assert(v->samples[0] == ('B' - 128) * 16777216 && v->samples[1] == ('C' - 128) * 16777216);
        ++*static_cast<int *>(arg);
        return IDT_OK;
    };
    assert(ops->decode(nullptr, &s, 1, 2, audio, &calls) == IDT_OK && calls == 1);
    assert(ops->decode(nullptr, &s, 4, 2, audio, &calls) == IDT_DONE && calls == 1);
}
