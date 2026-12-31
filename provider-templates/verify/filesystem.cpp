// SPDX-License-Identifier: GPL-3.0-or-later
#include "host.hpp"
#include <infiltratr/filesystem_module_v2.h>
void verify(void *module)
{
    auto api = load<IfsFsModuleApiEntryV2>(module, IFS_FS_COMMON_EXPORT_V2);
    assert(ifs_fs_api_v2_valid(api, SAMPLE_ID));
    assert(!ifs_fs_api_v2_valid(api, "wrong-id"));
    assert(!api->query_group(IFS_FS_GROUP_CORE, 3, 4));
    assert(!api->query_group(IFS_FS_GROUP_VOLUME, 2, 2));
    auto core = reinterpret_cast<const IfsFsCoreOpsV2 *>(ifs_fs_group_v2(api, IFS_FS_GROUP_CORE));
    assert(core && core->header.capabilities == IFS_FS_CORE_PROBE);
    char sector[512] = SAMPLE_ID "\n";
    IfsFsHostRuntimeV2 host{};
    host.structure_bytes = sizeof(host);
    host.abi_version = IFS_FS_HOST_ABI_V2;
    host.capabilities = IFS_FS_HOST_READ_ONLY;
    host.volume_bytes = host.logical_sector_bytes = host.physical_sector_bytes =
        host.maximum_transfer_bytes = 512;
    host.context = sector;
    host.read_at = [](void *source, uint64_t offset, void *out, uint32_t n) {
        assert(offset == 0 && n == 512);
        std::memcpy(out, source, n);
        return 0;
    };
    host.allocate = [](void *, size_t n) { return std::malloc(n); };
    host.release = [](void *, void *p) { std::free(p); };
    uint32_t variant = 99;
    assert(core->probe(&host, &variant) == IFS_FS_OK && variant == 1);
    sector[0] = 0;
    variant = 99;
    assert(core->probe(&host, &variant) == IFS_FS_NOT_FOUND && variant == 99);
    assert(core->probe(nullptr, &variant) == IFS_FS_INVALID && variant == 99);
}
