// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtContainerV1>(module, IDT_CONTAINER, input);
    int calls = 0;
    auto track = [](void *arg, const IdtTrackV1 *t) {
        assert(t->index == 0 && !std::strcmp(t->codec, "sample"));
        ++*static_cast<int *>(arg);
        return IDT_OK;
    };
    auto packet = [](void *arg, const IdtPacketV1 *value) {
        assert(value->track == 0 && value->key_frame && value->data->length == 4);
        char buf[4];
        assert(idt_read_v1(value->data, 0, buf, 4) == IDT_OK && !std::memcmp(buf, "ABCD", 4));
        assert(idt_read_v1(value->data, 1, buf, 4) == IDT_LIMIT);
        ++*static_cast<int *>(arg);
        return IDT_OK;
    };
    assert(ops->tracks(nullptr, &s, track, &calls) == IDT_OK);
    assert(ops->packets(nullptr, &s, 0, 0, packet, &calls) == IDT_OK && calls == 2);
    assert(ops->packets(nullptr, &s, 1, 0, packet, &calls) == IDT_DONE && calls == 2);
}
