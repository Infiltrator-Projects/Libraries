// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// Expose one opaque packet. Its codec belongs to another provider.
int tracks(const IdtJobV1 *job, const IdtSourceV1 *src, IdtTrackConsumerV1 accept, void *user)
{
    if (!accept) return IDT_INVALID;
    if (int rc = open(job, src)) return rc;
    const IdtTrackV1 value{sizeof(value), IDT_ABI_V1, 0, "application/octet-stream",
                           "sample",      nullptr};
    return accept(user, &value);
}
int packets(const IdtJobV1 *job, const IdtSourceV1 *src, uint32_t track, int64_t time,
            IdtPacketConsumerV1 accept, void *user)
{
    if (!accept || time < 0) return IDT_INVALID;
    if (track || time > 0) return IDT_DONE;
    if (int rc = open(job, src)) return rc;
    struct Region {
        const IdtSourceV1 *source;
    } region{src};
    const IdtSourceV1 payload{sizeof(payload), IDT_ABI_V1, &region, src->length - start,
                              [](void *p, uint64_t offset, void *data, size_t n) {
                                  auto original = static_cast<Region *>(p)->source;
                                  if (offset > original->length - start) return IDT_LIMIT;
                                  return idt_read_v1(original, start + offset, data, n);
                              }};
    const IdtPacketV1 value{sizeof(value), IDT_ABI_V1, 0, 0, 0, 1, 1, &payload};
    return accept(user, &value);
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtContainerV1 ops{
        {sizeof(ops), IDT_ABI_V1, IDT_CONTAINER}, tracks, packets, nullptr};
    return family == IDT_CONTAINER && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
