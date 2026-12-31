// SPDX-License-Identifier: GPL-3.0-or-later
#include "identity.hpp"
#include <infiltratr/filesystem_module_v2.h>

// Synthetic probe only. No mount, formatter, disk path or write capability.
namespace
{
int probe(const IfsFsHostRuntimeV2 *host, uint32_t *variant)
{
    if (!variant || !ifs_fs_host_v2_valid(host)) return IFS_FS_INVALID;
    constexpr char marker[] = SAMPLE_ID "\n";
    uint8_t bytes[sizeof(marker) - 1];
    int rc = ifs_fs_host_read_bytes_v2(host, 0, bytes, sizeof(bytes));
    if (rc != IFS_FS_OK) return rc;
    for (size_t i = 0; i < sizeof(bytes); ++i)
        if (bytes[i] != static_cast<uint8_t>(marker[i])) return IFS_FS_NOT_FOUND;
    *variant = 1;
    return IFS_FS_OK;
}
constexpr auto core = [] {
    IfsFsCoreOpsV2 ops{};
    ops.header = {IFS_FS_GROUP_ABI_V2, sizeof(ops), IFS_FS_GROUP_CORE, 0, IFS_FS_CORE_PROBE};
    ops.probe = probe;
    return ops;
}();
const IfsFsGroupHeaderV2 *query(uint32_t group, uint32_t low, uint32_t high)
{
    return group == IFS_FS_GROUP_CORE && low <= IFS_FS_GROUP_ABI_V2 && high >= IFS_FS_GROUP_ABI_V2
               ? &core.header
               : nullptr;
}
constexpr IfsFsModuleApiV2 provider{IFS_FS_COMMON_ABI_V2,
                                    sizeof(IfsFsModuleApiV2),
                                    SAMPLE_ID,
                                    IFS_FS_PROFILE_HOSTED,
                                    IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE),
                                    query};
} // namespace
PROVIDER_EXPORT const IfsFsModuleApiV2 *infiltrator_filesystem_api_v2()
{
    return &provider;
}
