// SPDX-License-Identifier: GPL-3.0-or-later
#include "host.hpp"
#include <infiltratr/temporal_calendar.h>
void verify(void *module)
{
    auto meta = load<InfiltratrTemporalResourceMetadataEntry>(
        module, INFILTRATR_TEMPORAL_RESOURCE_METADATA_SYMBOL);
    assert(meta->abi_version == 1 && meta->struct_size >= sizeof(*meta) &&
           !std::strcmp(meta->id, SAMPLE_ID) && !std::strcmp(meta->name, SAMPLE_LABEL));
    char text[32] = "preserved";
    size_t size = 91;
    auto p = load<InfiltratrTemporalCalendarProviderEntry>(
        module, INFILTRATR_TEMPORAL_CALENDAR_PROVIDER_SYMBOL);
    assert(meta->kind == INFILTRATR_TEMPORAL_RESOURCE_CALENDAR);
    assert(p->abi_version == 1 && p->struct_size >= sizeof(*p) &&
           !std::strcmp(meta->id, p->calendar_id));
    InfiltratrTemporalCalendarFields f{};
    assert(p->fields_from_jdn(p, 123, &f) && f.year == 1 && f.month == 3 && f.day == 4);
    auto part = INFILTRATR_TEMPORAL_CALENDAR_DATE_PART_FULL;
    assert(!p->format(p, 123, part, text, 10, &size) && size == 91 &&
           !std::strcmp(text, "preserved"));
    assert(p->format(p, 123, part, text, sizeof(text), &size) && size == 10 &&
           !std::strcmp(text, "0001-03-04"));
    int64_t result = 7;
    assert(!p->add_years(p, 2, INT32_MAX, &result) && result == 7);
    assert(p->period_start(p, 123, &result) && result == 120);
    assert(p->add_periods(p, 123, -1, &result) && result == 113);
    assert(p->add_years(p, 123, 1, &result) && result == 223);
}
