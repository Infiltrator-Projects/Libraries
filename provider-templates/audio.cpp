// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// Convert unsigned 8-bit mono at 8 kHz to the neutral signed PCM representation.
int decode(const IdtJobV1 *job, const IdtSourceV1 *src, uint64_t first, size_t limit,
           IdtSoundConsumerV1 accept, void *user)
{
    if (!accept || !limit) return IDT_INVALID;
    if (int rc = open(job, src)) return rc;
    const uint64_t frames = src->length - start;
    if (first >= frames) return IDT_DONE;
    while (limit && first < frames) {
        if (int rc = idt_job_status_v1(job)) return rc;
        uint8_t raw[256];
        int32_t pcm[256];
        size_t count = limit < 256 ? limit : 256;
        if (count > frames - first) count = static_cast<size_t>(frames - first);
        if (int rc = idt_read_v1(src, start + first, raw, count)) return rc;
        for (size_t i = 0; i < count; ++i)
            pcm[i] = (int32_t(raw[i]) - 128) * 16777216;
        const IdtSoundV1 sound{sizeof(sound), IDT_ABI_V1, 8000, 1, first, count, pcm};
        if (int rc = accept(user, &sound)) return rc;
        first += count;
        limit -= count;
    }
    return IDT_OK;
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtAudioV1 ops{{sizeof(ops), IDT_ABI_V1, IDT_AUDIO}, decode, nullptr};
    return family == IDT_AUDIO && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
