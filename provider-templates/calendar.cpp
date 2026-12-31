// SPDX-License-Identifier: GPL-3.0-or-later
#include "identity.hpp"
#include <infiltratr/temporal_calendar.h>

// A deliberately synthetic test chronology. JDN 0 starts a 100-day year
// with ten periods of ten days. Years 0 through 9999 fit the sample renderer.
namespace
{
using Calendar = InfiltratrTemporalCalendarProvider;
using Fields = InfiltratrTemporalCalendarFields;
constexpr int64_t limit = 1000000;
bool valid(int64_t jdn)
{
    return jdn >= 0 && jdn < limit;
}
bool fields(const Calendar *, int64_t jdn, Fields *out)
{
    if (!out || !valid(jdn)) return false;
    *out = {jdn / 100, int32_t(jdn / 10 % 10 + 1), int32_t(jdn % 10 + 1), 0, false};
    return true;
}
bool format(const Calendar *self, int64_t jdn, InfiltratrTemporalCalendarDatePart part, char *out,
            size_t capacity, size_t *length)
{
    Fields date{};
    if (!out || !length || !fields(self, jdn, &date)) return false;
    char line[11]{};
    size_t used = 0;
    auto digits = [&](int64_t value, unsigned width) {
        used += width;
        for (unsigned i = 1; i <= width; ++i) {
            line[used - i] = char('0' + value % 10);
            value /= 10;
        }
    };
    switch (part) {
    case INFILTRATR_TEMPORAL_CALENDAR_DATE_PART_YEAR:
        digits(date.year, 4);
        break;
    case INFILTRATR_TEMPORAL_CALENDAR_DATE_PART_MONTH:
        digits(date.month, 2);
        break;
    case INFILTRATR_TEMPORAL_CALENDAR_DATE_PART_DAY:
        digits(date.day, 2);
        break;
    case INFILTRATR_TEMPORAL_CALENDAR_DATE_PART_SHORT:
    case INFILTRATR_TEMPORAL_CALENDAR_DATE_PART_FULL:
        digits(date.year, 4);
        line[used++] = '-';
        digits(date.month, 2);
        line[used++] = '-';
        digits(date.day, 2);
        break;
    default:
        return false;
    }
    if (capacity <= used) return false;
    for (size_t i = 0; i <= used; ++i)
        out[i] = line[i];
    *length = used;
    return true;
}
bool start(const Calendar *, int64_t jdn, int64_t *out)
{
    if (!out || !valid(jdn)) return false;
    *out = jdn - jdn % 10;
    return true;
}
template <int days> bool move(const Calendar *, int64_t jdn, int32_t amount, int64_t *out)
{
    if (!out || !valid(jdn)) return false;
    int64_t target = jdn + int64_t(amount) * days;
    if (!valid(target)) return false;
    *out = target;
    return true;
}
constexpr InfiltratrTemporalResourceMetadata metadata{sizeof(InfiltratrTemporalResourceMetadata),
                                                      INFILTRATR_TEMPORAL_RESOURCE_METADATA_ABI,
                                                      INFILTRATR_TEMPORAL_RESOURCE_CALENDAR,
                                                      SAMPLE_ID,
                                                      SAMPLE_LABEL,
                                                      false,
                                                      false,
                                                      false};
constexpr Calendar provider{sizeof(Calendar), INFILTRATR_TEMPORAL_CALENDAR_PROVIDER_ABI,
                            SAMPLE_ID,        fields,
                            format,           start,
                            move<10>,         move<100>};
} // namespace
PROVIDER_EXPORT const InfiltratrTemporalResourceMetadata *infiltratr_temporal_resource_metadata_v1()
{
    return &metadata;
}
PROVIDER_EXPORT const Calendar *infiltratr_temporal_calendar_provider_v1()
{
    return &provider;
}
