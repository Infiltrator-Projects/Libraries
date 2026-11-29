/* SPDX-License-Identifier: GPL-3.0-or-later
 * Optional Common V2 deleted-file recovery, independent of ordinary repair.
 * Recovery is never automatic: the caller selects a candidate and expressly
 * accepts that free blocks may have been overwritten since deletion.
 */
#ifndef INFILTRATR_FILESYSTEM_DELETED_V2_H
#define INFILTRATR_FILESYSTEM_DELETED_V2_H
#include <infiltratr/filesystem_media_v2.h>

#define IFS_FS_DELETED_CONTIGUOUS_POSSIBLE (UINT32_C(1)<<0)
#define IFS_FS_DELETED_NAME_PARTIAL        (UINT32_C(1)<<1)
#define IFS_FS_DELETED_ASSUME_CONTIGUOUS   (UINT32_C(1)<<0)

typedef struct {
    uint32_t structure_bytes, flags;
    uint64_t cookie, next_cookie, size_bytes;
    uint32_t fingerprint, reserved;
    char name_hint[256]; /* UTF-8, NUL-terminated; may omit lost characters. */
} IfsFsDeletedEntryV2;

/* A cookie/fingerprint identifies a provider-selected deleted entry in one
 * directory and mounted generation. Discard after any media mutation.
 * next() starts at zero and returns END at exhaustion, not a fabricated
 * live file. A possible contiguous candidate is not a guarantee of content.
 * restore() takes an explicit new basename (not a path), rejects a live
 * collision and checks current allocation again before any mutation.
 * No automatic truncation, overwrite of live data or success for a partial
 * recovery. Providers may reject unsupported or ambiguous candidates.
 */
typedef struct {
    IfsFsVolumeInodeOpsV2 inodes;
    uint32_t deleted_abi, deleted_reserved;
    int (*next)(void *volume,const char *directory,uint64_t first_cookie,
                IfsFsDeletedEntryV2 *candidate);
    int (*restore)(void *volume,const char *directory,uint64_t cookie,
                   uint32_t fingerprint,const char *new_basename,
                   uint32_t flags,uint64_t *restored_bytes);
} IfsFsDeletedRecoveryOpsV2;

static inline const IfsFsDeletedRecoveryOpsV2 *
ifs_fs_deleted_recovery_v2(const IfsFsModuleApiV2 *api)
{
    const IfsFsGroupHeaderV2 *g=ifs_fs_group_v2(api,IFS_FS_GROUP_VOLUME);
    if(!g || g->structure_bytes<sizeof(IfsFsDeletedRecoveryOpsV2) ||
       !(g->capabilities&IFS_FS_VOLUME_QUERY))return NULL;
    const IfsFsDeletedRecoveryOpsV2 *p=(const IfsFsDeletedRecoveryOpsV2 *)g;
    return p->deleted_abi==IFS_FS_GROUP_ABI_V2 && !p->deleted_reserved &&
        p->next && p->restore?p:NULL;
}
#endif
