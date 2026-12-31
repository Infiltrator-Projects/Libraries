// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// A single named member. The host decides whether and where to publish the bytes.
constexpr char member_name[] = "item.bin";
int list(const IdtJobV1 *job, const IdtSourceV1 *src, IdtMemberConsumerV1 accept, void *user)
{
    if (!accept) return IDT_INVALID;
    if (int rc = open(job, src)) return rc;
    const IdtMemberV1 item{sizeof(item),        IDT_ABI_V1,  0,
                           src->length - start, IDT_REGULAR, member_name};
    return accept(user, &item);
}
int extract(const IdtJobV1 *job, const IdtSourceV1 *src, uint64_t index, IdtSinkV1 *out)
{
    if (index) return IDT_DONE;
    if (int rc = open(job, src)) return rc;
    return copy(job, src, start, out);
}
int create(const IdtJobV1 *job, const IdtItemV1 *items, size_t count, IdtSinkV1 *out)
{
    if (int rc = idt_job_status_v1(job)) return rc;
    if (count != 1) return IDT_UNSUPPORTED;
    if (!items || items->struct_size < sizeof(*items) || items->abi_version != IDT_ABI_V1)
        return IDT_INVALID;
    const auto &entry = items->member;
    if (entry.struct_size < sizeof(entry) || entry.abi_version != IDT_ABI_V1 || !entry.path ||
        idt_read_v1(items->data, 0, nullptr, 0) || entry.length != items->data->length)
        return IDT_INVALID;
    if (entry.kind != IDT_REGULAR) return IDT_UNSUPPORTED;
    for (size_t i = 0; i < sizeof(member_name); ++i)
        if (entry.path[i] != member_name[i]) return IDT_UNSUPPORTED;
    if (int rc = idt_write_v1(out, signature, start)) return rc;
    return copy(job, items->data, 0, out);
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtArchiveV1 ops{
        {sizeof(ops), IDT_ABI_V1, IDT_ARCHIVE}, list, extract, create};
    return family == IDT_ARCHIVE && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
