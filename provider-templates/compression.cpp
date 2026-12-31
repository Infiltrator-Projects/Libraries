// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// A byte run consists of a nonzero count followed by the byte.
int expand(const IdtJobV1 *job, const IdtSourceV1 *src, IdtSinkV1 *out)
{
    if (int rc = open(job, src)) return rc;
    if (int rc = idt_write_v1(out, nullptr, 0)) return rc;
    if ((src->length - start) % 2) return IDT_CORRUPT;
    for (uint64_t at = start; at < src->length; at += 2) {
        if (int rc = idt_job_status_v1(job)) return rc;
        uint8_t pair[2], data[255];
        if (int rc = idt_read_v1(src, at, pair, sizeof(pair))) return rc;
        if (!pair[0]) return IDT_CORRUPT;
        for (unsigned i = 0; i < pair[0]; ++i)
            data[i] = pair[1];
        if (int rc = idt_write_v1(out, data, pair[0])) return rc;
    }
    return IDT_OK;
}
int compress(const IdtJobV1 *job, const IdtSourceV1 *src, IdtSinkV1 *out)
{
    if (int rc = idt_job_status_v1(job)) return rc;
    if (int rc = idt_read_v1(src, 0, nullptr, 0)) return rc;
    if (int rc = idt_write_v1(out, signature, start)) return rc;
    uint8_t pair[2]{};
    for (uint64_t at = 0; at < src->length; ++at) {
        if (int rc = idt_job_status_v1(job)) return rc;
        uint8_t value;
        if (int rc = idt_read_v1(src, at, &value, 1)) return rc;
        if (pair[0] && (pair[0] == 255 || value != pair[1])) {
            if (int rc = idt_write_v1(out, pair, 2)) return rc;
            pair[0] = 0;
        }
        ++pair[0];
        pair[1] = value;
    }
    return pair[0] ? idt_write_v1(out, pair, 2) : IDT_OK;
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtCompressionV1 ops{
        {sizeof(ops), IDT_ABI_V1, IDT_COMPRESSION}, expand, compress};
    return family == IDT_COMPRESSION && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
