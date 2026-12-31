// SPDX-License-Identifier: GPL-3.0-or-later
#include "identity.hpp"
#include <infiltratr/temporal_clock_resource.h>

// Synthetic ten-second cycle. Unrelated to any installed production clock.
namespace
{
using Clock = InfiltratrTemporalClockProvider;
constexpr int64_t second = 1000000;
int64_t position(int64_t time)
{
    constexpr int64_t cycle = 10 * second;
    return (time % cycle + cycle) % cycle;
}
bool format(const Clock *, const char *, int64_t time, int32_t, bool, bool, double, double,
            char *out, size_t size, size_t *length)
{
    if (!out || size < 2 || !length) return false;
    out[0] = char('0' + position(time) / second);
    out[1] = '\0';
    *length = 1;
    return true;
}
bool next(const Clock *, int64_t time, int32_t, bool, double, double, uint32_t *ms)
{
    if (!ms) return false;
    *ms = uint32_t((second - position(time) % second + 999) / 1000);
    return true;
}
constexpr InfiltratrTemporalResourceMetadata metadata{sizeof(InfiltratrTemporalResourceMetadata),
                                                      INFILTRATR_TEMPORAL_RESOURCE_METADATA_ABI,
                                                      INFILTRATR_TEMPORAL_RESOURCE_CLOCK,
                                                      SAMPLE_ID,
                                                      SAMPLE_LABEL,
                                                      false,
                                                      false,
                                                      false};
constexpr Clock provider{sizeof(Clock), INFILTRATR_TEMPORAL_CLOCK_PROVIDER_ABI, SAMPLE_ID, format,
                         next};
} // namespace
PROVIDER_EXPORT const InfiltratrTemporalResourceMetadata *infiltratr_temporal_resource_metadata_v1()
{
    return &metadata;
}
PROVIDER_EXPORT const Clock *infiltratr_temporal_clock_provider_v1()
{
    return &provider;
}
