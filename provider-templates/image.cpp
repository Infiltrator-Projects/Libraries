// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// The example format holds a single straight-alpha RGBA pixel.
int encode(const IdtJobV1 *job, const IdtPictureV1 *picture, IdtSinkV1 *out)
{
    if (int rc = idt_job_status_v1(job)) return rc;
    if (!idt_picture_valid_v1(picture, 1, 1)) return IDT_INVALID;
    if (int rc = idt_write_v1(out, signature, start)) return rc;
    return idt_write_v1(out, picture->rgba, 4);
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtImageV1 ops{{sizeof(ops), IDT_ABI_V1, IDT_IMAGE}, pixel, encode};
    return family == IDT_IMAGE && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
