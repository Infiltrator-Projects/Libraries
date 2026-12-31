// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtDocumentV1>(module, IDT_DOCUMENT, input);
    int calls = 0;
    Bytes output;
    auto dest = sink(output);
    uint32_t pages = 0;
    assert(ops->pages(nullptr, &s, &pages) == IDT_OK && pages == 1);
    assert(ops->render(nullptr, &s, 0, 1, 1, picture, &calls) == IDT_OK && calls == 1);
    assert(ops->text(nullptr, &s, 0, &dest) == IDT_OK && output == "ABCD");
    assert(ops->text(nullptr, &s, 1, &dest) == IDT_DONE && output == "ABCD");
}
