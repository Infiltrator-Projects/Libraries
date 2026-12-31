// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtArchiveV1>(module, IDT_ARCHIVE, input);
    int calls = 0;
    Bytes output;
    auto dest = sink(output);
    auto visit = [](void *arg, const IdtMemberV1 *m) {
        assert(!std::strcmp(m->path, "item.bin") && m->index == 0 && m->length == 4);
        ++*static_cast<int *>(arg);
        return IDT_OK;
    };
    assert(ops->list(nullptr, &s, visit, &calls) == IDT_OK && calls == 1);
    assert(ops->extract(nullptr, &s, 1, &dest) == IDT_DONE && output.empty());
    assert(ops->extract(nullptr, &s, 0, &dest) == IDT_OK && output == "ABCD");
    auto member = source(output);
    const IdtItemV1 item{
        sizeof(item), 1, {sizeof(IdtMemberV1), 1, 0, 4, IDT_REGULAR, "item.bin"}, &member};
    Bytes wire;
    auto destination = sink(wire);
    assert(ops->create(nullptr, &item, 1, &destination) == IDT_OK && wire == input);
}
