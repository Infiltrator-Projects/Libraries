// SPDX-License-Identifier: GPL-3.0-or-later
#include "data.hpp"

void verify(void *module)
{
    Bytes input = Bytes(header) + "ABCD";
    auto s = source(input);
    auto ops = operations<IdtCompressionV1>(module, IDT_COMPRESSION, input);
    Bytes output;
    auto dest = sink(output);
    assert(ops->expand(&stopped, &s, &dest) == IDT_CANCELLED && output.empty());
    Bytes raw = Bytes(300, 'Q') + Bytes(5, '\0') + "ABCD";
    auto plain = source(raw);
    assert(ops->compress(nullptr, &plain, &dest) == IDT_OK);
    auto packed = source(output);
    Bytes result;
    auto writer = sink(result, 254);
    assert(ops->expand(nullptr, &packed, &writer) == IDT_LIMIT && result.empty());
    writer = sink(result, raw.size());
    assert(ops->expand(nullptr, &packed, &writer) == IDT_OK && result == raw && !writer.remaining);
    output[prefix] = 0;
    assert(ops->expand(nullptr, &packed, &writer) == IDT_CORRUPT);
}
