// SPDX-License-Identifier: GPL-3.0-or-later
#include "datatype.hpp"
namespace demo
{
// One frame with a one-second presentation interval.
int frame(const IdtJobV1 *job, const IdtSourceV1 *src, int64_t time, uint32_t width,
          uint32_t height, IdtFrameConsumerV1 accept, void *user)
{
    if (!accept || time < 0) return IDT_INVALID;
    if (time >= 1000000) return IDT_DONE;
    struct Context {
        IdtFrameConsumerV1 accept;
        void *user;
    } context{accept, user};
    return pixel(
        job, src, width, height,
        [](void *arg, const IdtPictureV1 *pic) {
            auto &ctx = *static_cast<Context *>(arg);
            const IdtFrameV1 value{sizeof(value), IDT_ABI_V1, 0, 1000000, *pic};
            return ctx.accept(ctx.user, &value);
        },
        &context);
}
const IdtGroupV1 *query(uint32_t family, uint32_t version)
{
    static constexpr IdtVideoV1 ops{{sizeof(ops), IDT_ABI_V1, IDT_VIDEO}, frame, nullptr};
    return family == IDT_VIDEO && version == IDT_ABI_V1 ? &ops.header : nullptr;
}
} // namespace demo
