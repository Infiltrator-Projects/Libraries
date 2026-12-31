// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "identity.hpp"
#include <infiltratr/datatype_contract_v1.h>

// Replace the sample signature and payload when implementing your format.
// The host never receives a list of known signatures.
namespace demo
{
constexpr char signature[] = SAMPLE_ID "\n";
constexpr size_t start = sizeof(signature) - 1;

inline int probe(const uint8_t *prefix, size_t size, uint64_t length)
{
    if (!prefix || size < start || size > length) return 0;
    for (size_t i = 0; i < start; ++i)
        if (prefix[i] != static_cast<uint8_t>(signature[i])) return 0;
    return 100;
}

inline int open(const IdtJobV1 *job, const IdtSourceV1 *source)
{
    if (int rc = idt_job_status_v1(job)) return rc;
    uint8_t header[start];
    if (int rc = idt_read_v1(source, 0, header, start)) return rc;
    return probe(header, start, source->length) ? IDT_OK : IDT_CORRUPT;
}

inline int copy(const IdtJobV1 *job, const IdtSourceV1 *src, uint64_t offset, IdtSinkV1 *dest)
{
    if (int rc = idt_read_v1(src, offset, nullptr, 0)) return rc;
    if (int rc = idt_write_v1(dest, nullptr, 0)) return rc;
    uint8_t block[4096];
    while (offset < src->length) {
        if (int rc = idt_job_status_v1(job)) return rc;
        size_t size = src->length - offset > sizeof(block)
                          ? sizeof(block)
                          : static_cast<size_t>(src->length - offset);
        if (int rc = idt_read_v1(src, offset, block, size)) return rc;
        if (int rc = idt_write_v1(dest, block, size)) return rc;
        offset += size;
    }
    return IDT_OK;
}

inline int pixel(const IdtJobV1 *job, const IdtSourceV1 *src, uint32_t width, uint32_t height,
                 IdtPictureConsumerV1 accept, void *user)
{
    if (!width || !height || !accept) return IDT_INVALID;
    if (int rc = open(job, src)) return rc;
    if (src->length != start + 4) return IDT_CORRUPT;
    uint8_t rgba[4];
    if (int rc = idt_read_v1(src, start, rgba, 4)) return rc;
    const IdtPictureV1 picture{sizeof(picture), IDT_ABI_V1, 1, 1, 4, 4, rgba};
    return accept(user, &picture);
}

extern const IdtGroupV1 *query(uint32_t family, uint32_t version);
inline constexpr IdtProviderV1 provider{
    sizeof(IdtProviderV1),      IDT_ABI_V1, SAMPLE_ID, SAMPLE_LABEL,
    "application/x-" SAMPLE_ID, SAMPLE_ID,  probe,     query};
} // namespace demo

PROVIDER_EXPORT const IdtProviderV1 *infiltratr_datatype_provider_v1()
{
    return &demo::provider;
}
