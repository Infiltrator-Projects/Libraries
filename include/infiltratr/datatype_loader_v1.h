/* SPDX-License-Identifier: GPL-3.0-or-later
 * Hosted adapter. Inspect one already-open trusted module. A freestanding
 * loader can instead resolve IDT_EXPORT_V1 itself and use the same validators. */
#ifndef INFILTRATR_DATATYPE_LOADER_V1_H
#define INFILTRATR_DATATYPE_LOADER_V1_H

#include <infiltratr/datatype_contract_v1.h>
#include <infiltratr/dynlib.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline const IdtProviderV1 *idt_inspect_loaded_v1(const InfiltratrDynlib *library)
{
    IdtEntryV1 entry = NULL;
    const IdtProviderV1 *provider;
    if (!infiltratr_dynlib_is_open(library) ||
        !infiltratr_dynlib_symbol(library, IDT_EXPORT_V1, &entry, sizeof(entry)) || !entry)
        return NULL;
    provider = entry();
    return idt_provider_valid_v1(provider) ? provider : NULL;
}

#ifdef __cplusplus
}
#endif
#endif
