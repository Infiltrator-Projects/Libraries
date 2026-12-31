// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// A single-page document. Four printable ASCII characters double as the page colour.
int pages(const IdtJobV1 *job, const IdtSourceV1 *src, uint32_t *count)
{
    if (!count) return IDT_INVALID;
    if (int rc = open(job, src)) return rc;
    if (src->length != start + 4) return IDT_CORRUPT;
    uint8_t data[4];
    if (int rc = idt_read_v1(src, start, data, 4)) return rc;
    for (uint8_t c : data)
        if (c < 32 || c > 126) return IDT_CORRUPT;
    *count = 1;
    return IDT_OK;
}
int render(const IdtJobV1 *job, const IdtSourceV1 *src, uint32_t page, uint32_t width,
           uint32_t height, IdtPictureConsumerV1 accept, void *user)
{
    if (page) return IDT_DONE;
    uint32_t count;
    if (int rc = pages(job, src, &count)) return rc;
    return pixel(job, src, width, height, accept, user);
}
int text(const IdtJobV1 *job, const IdtSourceV1 *src, uint32_t page, IdtSinkV1 *out)
{
    if (page) return IDT_DONE;
    uint32_t count;
    if (int rc = pages(job, src, &count)) return rc;
    return copy(job, src, start, out);
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtDocumentV1 ops{
        {sizeof(ops), IDT_ABI_V1, IDT_DOCUMENT}, pages, render, text};
    return family == IDT_DOCUMENT && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
