/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef INFILTRATR_FILESYSTEM_FORMAT_CHOICES_V2_H
#define INFILTRATR_FILESYSTEM_FORMAT_CHOICES_V2_H
#include <infiltratr/filesystem_module_v2.h>

/* An opt-in VOLUME.format request. Read each managed allocation unit before
 * publishing a new volume and exclude confirmed unreadable units using the
 * native format's own metadata. Without this bit, no scan is implied. */
#define IFS_FS_FORMAT_SCAN_BAD_UNITS (UINT32_C(1) << 8)

/* A provider enumerates its exact formatter inputs without opening a device.
 * Each choice has the probe result normally expected for that input. For
 * historical formats with no producer discriminator, the alternate result
 * is also valid. Set both results equal when there is only one. */
typedef struct {
    uint32_t structure_bytes, supported_format_flags, alternate_probe_variant;
    uint32_t reserved;
    IfsFsFormatProfileV2 profile;
    char name[80]; /* Printable UTF-8 display name with a terminating NUL. */
} IfsFsFormatChoiceV2;

typedef struct {
    IfsFsFormatProfileOpsV2 base;
    /* Dense index from zero. Return IFS_FS_END after the last choice. */
    int (*get_choice)(uint32_t index, IfsFsFormatChoiceV2 *choice);
} IfsFsFormatChoicesOpsV2;

static inline const IfsFsFormatChoicesOpsV2 *
ifs_fs_format_choices_v2(const IfsFsModuleApiV2 *api)
{
    const IfsFsGroupHeaderV2 *g = ifs_fs_group_v2(api, IFS_FS_GROUP_FORMAT_PROFILE);
    if (!g || g->structure_bytes < sizeof(IfsFsFormatChoicesOpsV2)) return NULL;
    const IfsFsFormatChoicesOpsV2 *ops = (const IfsFsFormatChoicesOpsV2 *)g;
    return ops->get_choice ? ops : NULL;
}

static inline int ifs_fs_format_choice_v2_valid(const IfsFsFormatChoiceV2 *choice)
{
    if (!choice || choice->structure_bytes < sizeof(*choice) || choice->reserved ||
        !ifs_fs_format_profile_v2_valid(&choice->profile) || !choice->name[0])
        return 0;
    for (size_t i = 0; i < sizeof(choice->name); ++i) {
        unsigned char c = (unsigned char)choice->name[i];
        if (!c) return 1;
        if (c < 32 || c == 127) return 0;
    }
    return 0;
}
#endif
