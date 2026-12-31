// SPDX-License-Identifier: GPL-3.0-or-later
#include "host.hpp"
#include <infiltratr/temporal_clock_resource.h>
void verify(void *module)
{
    auto meta = load<InfiltratrTemporalResourceMetadataEntry>(
        module, INFILTRATR_TEMPORAL_RESOURCE_METADATA_SYMBOL);
    assert(meta->abi_version == 1 && meta->struct_size >= sizeof(*meta) &&
           !std::strcmp(meta->id, SAMPLE_ID) && !std::strcmp(meta->name, SAMPLE_LABEL));
    char text[32] = "preserved";
    size_t size = 91;
    auto p = load<InfiltratrTemporalClockProviderEntry>(module,
                                                        INFILTRATR_TEMPORAL_CLOCK_PROVIDER_SYMBOL);
    assert(meta->kind == INFILTRATR_TEMPORAL_RESOURCE_CLOCK);
    assert(p->abi_version == 1 && p->struct_size >= sizeof(*p) &&
           !std::strcmp(meta->id, p->clock_id));
    auto show = [&](int64_t time, size_t cap) {
        return p->format(p, "en", time, 0, false, false, 0, 0, text, cap, &size);
    };
    assert(!show(0, 1) && size == 91 && !std::strcmp(text, "preserved"));
    assert(show(-1, sizeof(text)) && size == 1 && !std::strcmp(text, "9"));
    assert(show(10000000, sizeof(text)) && !std::strcmp(text, "0"));
    uint32_t delay{};
    assert(p->next_tick(p, -1, 0, false, 0, 0, &delay) && delay == 1);
    assert(p->next_tick(p, 0, 0, false, 0, 0, &delay) && delay == 1000);
}
