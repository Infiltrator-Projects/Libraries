// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "host.hpp"
#include <infiltratr/datatype_contract_v1.h>
#include <string>

using Bytes = std::string;
constexpr char header[] = SAMPLE_ID "\n";
constexpr size_t prefix = sizeof(header) - 1;
IdtSourceV1 source(Bytes &b)
{
    return {sizeof(IdtSourceV1), 1, &b, b.size(),
            [](void *arg, uint64_t offset, void *to, size_t n) {
                auto &value = *static_cast<Bytes *>(arg);
                assert(offset <= value.size() && n <= value.size() - offset);
                std::memcpy(to, value.data() + offset, n);
                return IDT_OK;
            }};
}
IdtSinkV1 sink(Bytes &b, size_t limit = 2048)
{
    return {sizeof(IdtSinkV1), 1, &b, limit, [](void *arg, const void *data, size_t n) {
                static_cast<Bytes *>(arg)->append(static_cast<const char *>(data), n);
                return IDT_OK;
            }};
}
int picture(void *arg, const IdtPictureV1 *value)
{
    assert(idt_picture_valid_v1(value, 1, 1) && !std::memcmp(value->rgba, "ABCD", 4));
    ++*static_cast<int *>(arg);
    return IDT_OK;
}
template <class Ops> const Ops *operations(void *module, uint32_t family, const Bytes &input)
{
    auto p = load<IdtEntryV1>(module, IDT_EXPORT_V1);
    assert(idt_provider_valid_v1(p) && !std::strcmp(p->id, SAMPLE_ID));
    auto data = reinterpret_cast<const uint8_t *>(input.data());
    assert(p->probe(data, input.size(), input.size()) == 100);
    assert(!p->probe(data, prefix - 1, input.size()));
    assert(!p->probe(data + 1, prefix, input.size()));
    assert(!p->query(999, 1));
    assert(!p->query(family, 2));
    auto ops = reinterpret_cast<const Ops *>(idt_group_v1(p, family));
    assert(ops);
    return ops;
}

inline int cancel(void *)
{
    return 1;
}
inline constexpr IdtJobV1 stopped{sizeof(IdtJobV1), 1, nullptr, cancel, nullptr, nullptr, nullptr};
