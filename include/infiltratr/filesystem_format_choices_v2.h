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

/* Optional native formatter inputs which cannot be encoded in a label or
 * an enumerated variant. A zero inode_count selects the provider default;
 * NULL filesystem_name selects its default. Name and label are independent.
 * All nondefault options must be advertised by the provider. Providers reject
 * unsupported values before altering the target. The existing choices
 * prefix and VOLUME.format remain unchanged. */
#define IFS_FS_FORMAT_OPTION_INODE_COUNT (UINT32_C(1) << 0)
#define IFS_FS_FORMAT_OPTION_FILESYSTEM_NAME (UINT32_C(1) << 1)
#define IFS_FS_FORMAT_OPTION_ALL ((UINT32_C(1) << 2) - 1u)
typedef struct {
    uint32_t structure_bytes, variant, flags, inode_count;
    const char *label, *filesystem_name;
} IfsFsFormatRequestV2;
typedef struct {
    IfsFsFormatChoicesOpsV2 choices;
    uint32_t options_abi, supported_options;
    int (*format_options)(const IfsFsHostRuntimeV2 *, const IfsFsFormatRequestV2 *);
} IfsFsFormatOptionsOpsV2;
static inline const IfsFsFormatOptionsOpsV2 *
ifs_fs_format_options_v2(const IfsFsModuleApiV2 *api)
{
    const IfsFsFormatChoicesOpsV2 *choices=ifs_fs_format_choices_v2(api);
    if(!choices || choices->base.header.structure_bytes<sizeof(IfsFsFormatOptionsOpsV2))
        return NULL;
    const IfsFsFormatOptionsOpsV2 *p=(const IfsFsFormatOptionsOpsV2 *)choices;
    const IfsFsVolumeOpsV2 *volume=(const IfsFsVolumeOpsV2 *)ifs_fs_group_v2(api,IFS_FS_GROUP_VOLUME);
    if(!volume || !(volume->header.capabilities&IFS_FS_VOLUME_FORMAT) ||
       !volume->format || p->options_abi!=IFS_FS_GROUP_ABI_V2 ||
       !p->supported_options || (p->supported_options&~IFS_FS_FORMAT_OPTION_ALL) ||
       !p->format_options)return NULL;
    return p;
}
#endif
