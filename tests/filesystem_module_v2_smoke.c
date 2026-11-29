/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <infiltratr/filesystem_media_v2.h>
#include <infiltratr/filesystem_module_v2.h>
#include <infiltratr/filesystem_format_choices_v2.h>
#include <assert.h>
#include <string.h>

static int read_at(void *ctx,uint64_t at,void *dest,uint32_t length) {
    (void)ctx;(void)at;
    if(dest && length) memset(dest,0,length);
    return 0;
}
static int write_at(void *ctx,uint64_t at,const void *src,uint32_t length) {
    (void)ctx;(void)at;(void)src;(void)length;
    return 0;
}
static int flush(void *ctx) {(void)ctx;return 0;}
static uint64_t clock_ns(void *ctx) {(void)ctx;return 1u;}
static void *alloc(void *ctx,size_t n) {
    static unsigned char bytes[4096];(void)ctx;
    return n<=sizeof(bytes)?bytes:NULL;
}
static void release(void *ctx,void *ptr) {(void)ctx;(void)ptr;}
static int probe(const IfsFsHostRuntimeV2 *host,uint32_t *variant) {
    if(!ifs_fs_host_v2_valid(host) || !variant)return IFS_FS_INVALID;
    *variant=12u;return IFS_FS_OK;
}
static int format(const IfsFsHostRuntimeV2 *host,uint32_t variant,
                  const char *label,uint32_t flags) {
    (void)label;
    if(!ifs_fs_host_v2_valid(host) || flags || variant!=12u)
        return IFS_FS_INVALID;
    return host->capabilities & IFS_FS_HOST_READ_ONLY ?
        IFS_FS_ACCESS:IFS_FS_OK;
}
static IfsFsCoreOpsV2 core={
    .header={IFS_FS_GROUP_ABI_V2,sizeof(IfsFsCoreOpsV2),
        IFS_FS_GROUP_CORE,0u,IFS_FS_CORE_PROBE},
    .probe=probe
};
static IfsFsVolumeOpsV2 volume={
    .header={IFS_FS_GROUP_ABI_V2,sizeof(IfsFsVolumeOpsV2),
        IFS_FS_GROUP_VOLUME,0u,IFS_FS_VOLUME_FORMAT},
    .format=format
};
static int allocation_map(void *volume_context,uint64_t first,
    IfsFsAllocationRangeV2 *ranges,uint32_t capacity,uint32_t *written)
{
    (void)volume_context;(void)first;(void)ranges;(void)capacity;
    *written=0u;
    return IFS_FS_UNSUPPORTED;
}
static IfsFsAllocationOpsV2 allocation={
    .header={IFS_FS_GROUP_ABI_V2,sizeof(IfsFsAllocationOpsV2),
        IFS_FS_GROUP_ALLOCATION,0u,IFS_FS_ALLOCATION_MAP},
    .map=allocation_map
};
static int mock_mount(const IfsFsHostRuntimeV2 *h,void **v,IfsFsVolumeInfoV2 *i)
{
    (void)h;(void)v;(void)i;return IFS_FS_UNSUPPORTED;
}
static int default_profile(IfsFsFormatProfileV2 *p)
{
    if(!p || p->structure_bytes<sizeof(*p))return IFS_FS_INVALID;
    *p=(IfsFsFormatProfileV2){.structure_bytes=sizeof(*p),
        .format_variant=12u,.probe_variant=12u,.exact_block_bytes=65536u,
        .layout=IFS_FS_LAYOUT_MULTI_EXTENT,.minimum_bytes=65536u,
        .recommended_bytes=255u*1024u*1024u,.maximum_bytes=255u*1024u*1024u};
    return IFS_FS_OK;
}
static IfsFsFormatProfileOpsV2 profile_ops={
    .header={IFS_FS_GROUP_ABI_V2,sizeof(IfsFsFormatProfileOpsV2),
             IFS_FS_GROUP_FORMAT_PROFILE,0u,IFS_FS_FORMAT_PROFILE_DEFAULT},
    .get_default=default_profile
};
static const IfsFsGroupHeaderV2 *query(
    uint32_t id,uint32_t min,uint32_t max) {
    if(min>IFS_FS_GROUP_ABI_V2 || max<IFS_FS_GROUP_ABI_V2)return NULL;
    if(id==IFS_FS_GROUP_CORE)return &core.header;
    if(id==IFS_FS_GROUP_VOLUME)return &volume.header;
    if(id==IFS_FS_GROUP_ALLOCATION)return &allocation.header;
    if(id==IFS_FS_GROUP_FORMAT_PROFILE)return &profile_ops.header;
    return NULL;
}
static int mounted_volume_query(void *mount_context, IfsFsVolumeInfoV2 *info)
{
    (void)mount_context;
    if (!info || info->structure_bytes < sizeof(*info)) return IFS_FS_INVALID;
    return IFS_FS_OK;
}

/* A descriptor must not hide live callbacks behind absent capability bits.
 * In particular, mount/open/dir/plan callback groups are indivisible. */
static int orphan_unmount(void *volume_context) {
    (void)volume_context;
    return IFS_FS_OK;
}
static int mock_open(void *volume_context,const char *path,uint32_t flags,void **file) {
    (void)volume_context;(void)path;(void)flags;(void)file;
    return IFS_FS_UNSUPPORTED;
}
static int mock_close(void *volume_context,void *file) {
    (void)volume_context;(void)file;
    return IFS_FS_OK;
}
static int mock_open_dir(void *volume_context,const char *path,void **cursor) {
    (void)volume_context;(void)path;(void)cursor;
    return IFS_FS_UNSUPPORTED;
}
static int mock_map(void *volume_context,const char *path,uint64_t first,
                    IfsFsExtentV2 *extents,uint32_t cap,uint32_t *written) {
    (void)volume_context;(void)path;(void)first;(void)extents;(void)cap;(void)written;
    return IFS_FS_UNSUPPORTED;
}
static void mock_release_plan(void *volume_context,void *plan) {
    (void)volume_context;(void)plan;
}

static IfsFsVolumeMediaOpsV2 media_extension;
static const IfsFsGroupHeaderV2 *media_query(uint32_t id,uint32_t min,uint32_t max)
{
    if (min>IFS_FS_GROUP_ABI_V2 || max<IFS_FS_GROUP_ABI_V2) return NULL;
    if (id==IFS_FS_GROUP_VOLUME) return &media_extension.volume.header;
    if (id==IFS_FS_GROUP_CORE) return &core.header;
    return NULL;
}
static int media_inspect_fixture(const IfsFsMediaTargetV2 *t,IfsFsMediaInfoV2 *info)
{(void)t;(void)info;return IFS_FS_UNSUPPORTED;}
static void media_extension_test(void)
{
    IfsFsModuleApiV2 module={IFS_FS_COMMON_ABI_V2,sizeof(module),"media",
        IFS_FS_PROFILE_HOSTED,IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE)|
        IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME),media_query};
    media_extension.volume=volume;
    assert(!ifs_fs_volume_media_v2(&module));
    media_extension.volume.header.structure_bytes=sizeof(media_extension);
    media_extension.media_abi=IFS_FS_GROUP_ABI_V2;
    media_extension.media_capabilities=IFS_FS_MEDIA_INSPECT;
    assert(!ifs_fs_volume_media_v2(&module)); /* advertised without callback */
    media_extension.inspect=media_inspect_fixture;
    assert(ifs_fs_volume_media_v2(&module)==&media_extension);
    assert(ifs_fs_group_v2(&module,IFS_FS_GROUP_VOLUME)==&media_extension.volume.header);
    media_extension.media_reserved=1;
    assert(!ifs_fs_volume_media_v2(&module));
}

static IfsFsFormatOptionsOpsV2 option_fixture;
static const IfsFsGroupHeaderV2 *option_query(uint32_t id,uint32_t min,uint32_t max)
{
    if(min>2u||max<2u)return NULL;
    if(id==IFS_FS_GROUP_FORMAT_PROFILE)return &option_fixture.choices.base.header;
    if(id==IFS_FS_GROUP_VOLUME)return &volume.header;
    if(id==IFS_FS_GROUP_CORE)return &core.header;
    return NULL;
}
static int option_choice(uint32_t i,IfsFsFormatChoiceV2 *c)
{(void)i;(void)c;return IFS_FS_END;}
static int option_format(const IfsFsHostRuntimeV2 *h,const IfsFsFormatRequestV2 *r)
{(void)h;(void)r;return IFS_FS_UNSUPPORTED;}
static void option_extension_test(void)
{
    IfsFsModuleApiV2 api={IFS_FS_COMMON_ABI_V2,sizeof(api),"fat12",
        IFS_FS_PROFILE_HOSTED,IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE)|
        IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME)|IFS_FS_GROUP_BIT(IFS_FS_GROUP_FORMAT_PROFILE),option_query};
    option_fixture.choices.base=profile_ops;
    assert(!ifs_fs_format_options_v2(&api));
    option_fixture.choices.base.header.structure_bytes=sizeof(IfsFsFormatChoicesOpsV2);
    option_fixture.choices.get_choice=option_choice;
    assert(ifs_fs_format_choices_v2(&api)&&!ifs_fs_format_options_v2(&api));
    option_fixture.choices.base.header.structure_bytes=sizeof(option_fixture);
    option_fixture.options_abi=IFS_FS_GROUP_ABI_V2;
    option_fixture.supported_options=IFS_FS_FORMAT_OPTION_ALL;
    assert(!ifs_fs_format_options_v2(&api));
    option_fixture.format_options=option_format;
    assert(ifs_fs_format_options_v2(&api)==&option_fixture);
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    option_fixture.supported_options=UINT32_MAX;
    assert(!ifs_fs_format_options_v2(&api));
}


static IfsFsVolumeNameOpsV2 name_extension;
static const IfsFsGroupHeaderV2 *name_query(uint32_t id,uint32_t min,uint32_t max)
{
    if(min>2u||max<2u)return NULL;
    if(id==IFS_FS_GROUP_VOLUME)return &name_extension.identity.media.volume.header;
    if(id==IFS_FS_GROUP_CORE)return &core.header;
    return NULL;
}
static int name_get_fixture(void *v,char *p,uint32_t cap,uint32_t *n)
{(void)v;(void)p;(void)cap;(void)n;return IFS_FS_UNSUPPORTED;}
static int name_set_fixture(void *v,const char *p)
{(void)v;(void)p;return IFS_FS_UNSUPPORTED;}
static void name_extension_test(void)
{
    IfsFsModuleApiV2 api={2,sizeof(api),"fat12",IFS_FS_PROFILE_HOSTED,
        IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE)|IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME),name_query};
    IfsFsCoreOpsV2 saved=core;
    name_extension.identity.media.volume=volume;
    assert(!ifs_fs_volume_name_v2(&api));
    name_extension.identity.media.volume.header.structure_bytes=sizeof(name_extension);
    name_extension.identity.media.volume.header.capabilities|=IFS_FS_VOLUME_QUERY;
    name_extension.identity.media.volume.query=mounted_volume_query;
    core.header.capabilities|=IFS_FS_CORE_MOUNT;
    core.mount=mock_mount;core.unmount=orphan_unmount;
    name_extension.name_abi=2;
    name_extension.get_name=name_get_fixture;
    assert(!ifs_fs_volume_name_v2(&api));
    name_extension.set_name=name_set_fixture;
    assert(ifs_fs_volume_name_v2(&api)==&name_extension);
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    assert(!ifs_fs_volume_media_v2(&api));
    name_extension.name_reserved=1;
    assert(!ifs_fs_volume_name_v2(&api));
    core=saved;
}

int main(void) {
    media_extension_test();
    name_extension_test();
    option_extension_test();
    IfsFsModuleApiV2 api={
        .abi_version=IFS_FS_COMMON_ABI_V2,
        .structure_bytes=sizeof(IfsFsModuleApiV2),
        .format_id="fat12",
        .runtime_profiles=IFS_FS_PROFILE_HOSTED,
        .group_mask=IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE)|
                    IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME),
        .query_group=query
    };
    IfsFsHostRuntimeV2 host={0};
    uint32_t variant=0u;
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    assert(!ifs_fs_api_v2_valid(&api,"ntfs"));
    assert(ifs_fs_group_v2(&api,IFS_FS_GROUP_CORE)==&core.header);
    assert(ifs_fs_group_v2(&api,IFS_FS_GROUP_VOLUME)==&volume.header);
    api.group_mask|=IFS_FS_GROUP_BIT(IFS_FS_GROUP_FORMAT_PROFILE);
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    assert(ifs_fs_group_v2(&api,IFS_FS_GROUP_FORMAT_PROFILE)==&profile_ops.header);
    IfsFsFormatProfileV2 profile={.structure_bytes=sizeof(profile)};
    assert(profile_ops.get_default(&profile)==IFS_FS_OK);
    assert(ifs_fs_format_profile_v2_valid(&profile));
    profile.exact_block_bytes=1000u;
    assert(!ifs_fs_format_profile_v2_valid(&profile));
    assert(default_profile(&profile)==IFS_FS_OK);
    profile.maximum_bytes=profile.minimum_bytes;
    assert(!ifs_fs_format_profile_v2_valid(&profile));
    assert(default_profile(&profile)==IFS_FS_OK);
    profile.flags=UINT32_MAX;
    assert(!ifs_fs_format_profile_v2_valid(&profile));
    assert(default_profile(&profile)==IFS_FS_OK);
    profile.reserved=1u;
    assert(!ifs_fs_format_profile_v2_valid(&profile));
    profile_ops.get_default=NULL;
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    profile_ops.get_default=default_profile;
    api.group_mask&=~IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME);
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    api.group_mask=IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE)|IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME);
    api.group_mask=0;
    assert(!ifs_fs_api_v2_valid(&api,"fat12")); /* no CORE: reject */
    api.group_mask=IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE);
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    core.header.capabilities=IFS_FS_CORE_PROBE|IFS_FS_CORE_MOUNT;
    assert(!ifs_fs_api_v2_valid(&api,"fat12")); /* fake mount */
    core.header.capabilities=IFS_FS_CORE_PROBE;
    core.unmount=orphan_unmount;
    assert(!ifs_fs_api_v2_valid(&api,"fat12")); /* unadvertised unmount */
    core.unmount=NULL;
    assert(ifs_fs_api_v2_valid(&api,"fat12"));

    IfsFsHandlesV2 handles={0};
    handles.header=(IfsFsGroupHeaderV2){IFS_FS_GROUP_ABI_V2,
        sizeof(IfsFsHandlesV2),IFS_FS_GROUP_HANDLES,0u,IFS_FS_HANDLE_OPEN};
    handles.open=mock_open;
    handles.close=mock_close;
    assert(ifs_fs_group_v2_callbacks_valid(&handles.header));
    handles.open_dir=mock_open_dir;
    assert(!ifs_fs_group_v2_callbacks_valid(&handles.header)); /* orphan directory */
    handles.open_dir=NULL;
    handles.header.capabilities=IFS_FS_HANDLE_DIR;
    handles.open=NULL;
    assert(!ifs_fs_group_v2_callbacks_valid(&handles.header)); /* orphan close */

    IfsFsDefragOpsV2 defrag={0};
    defrag.header=(IfsFsGroupHeaderV2){IFS_FS_GROUP_ABI_V2,
        sizeof(IfsFsDefragOpsV2),IFS_FS_GROUP_DEFRAG,0u,IFS_FS_DEFRAG_MAP};
    defrag.map=mock_map;
    assert(ifs_fs_group_v2_callbacks_valid(&defrag.header));
    defrag.release_plan=mock_release_plan;
    assert(!ifs_fs_group_v2_callbacks_valid(&defrag.header)); /* orphan plan release */

    core.header.abi_version=1u;
    assert(!ifs_fs_api_v2_valid(&api,"fat12")); /* previous group version */
    core.header.abi_version=IFS_FS_GROUP_ABI_V2;
    api.group_mask|=IFS_FS_GROUP_BIT(IFS_FS_GROUP_VOLUME);
    volume.header.capabilities|=IFS_FS_VOLUME_REPAIR;
    assert(!ifs_fs_api_v2_valid(&api,"fat12")); /* fake repair */
    volume.header.capabilities=IFS_FS_VOLUME_FORMAT;
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    volume.query=mounted_volume_query;
    volume.header.capabilities|=IFS_FS_VOLUME_QUERY;
    assert(!ifs_fs_api_v2_valid(&api,"fat12")); /* no CORE mount lifecycle */
    volume.query=NULL;
    volume.header.capabilities=IFS_FS_VOLUME_FORMAT;
    assert(ifs_fs_api_v2_valid(&api,"fat12")); /* standalone format is valid */
    api.runtime_profiles=UINT64_C(1)<<17;
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    api.runtime_profiles=IFS_FS_PROFILE_HOSTED;
    api.abi_version=1u;
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    api.abi_version=IFS_FS_COMMON_ABI_V2;

    /* The additional Common V2 group is optional; old V2 descriptors
     * remain valid. Advertised allocation requires a mounted lifecycle
     * and a real callback pointer, not a root-file MAP convention. */
    api.group_mask|=IFS_FS_GROUP_BIT(IFS_FS_GROUP_ALLOCATION);
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    core.header.capabilities|=IFS_FS_CORE_MOUNT;
    core.mount=mock_mount;core.unmount=orphan_unmount;
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    allocation.map=NULL;
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    allocation.map=allocation_map;
    allocation.header.structure_bytes=sizeof(IfsFsGroupHeaderV2);
    assert(!ifs_fs_api_v2_valid(&api,"fat12"));
    allocation.header.structure_bytes=sizeof(IfsFsAllocationOpsV2);
    assert(ifs_fs_api_v2_valid(&api,"fat12"));
    IfsFsAllocationRangeV2 page[2]={{0u,512u,IFS_FS_SPACE_ALLOCATED,0u},
                                  {512u,512u,IFS_FS_SPACE_UNKNOWN,0u}};
    uint64_t next=0u,unknown=0u;
    assert(ifs_fs_allocation_page_v2_valid(2048u,0u,IFS_FS_OK,page,2u,2u,&next,&unknown));
    assert(next==1024u && unknown==512u);
    assert(!ifs_fs_allocation_page_v2_valid(2048u,next,IFS_FS_END,page,2u,0u,&next,&unknown));
    page[0]=(IfsFsAllocationRangeV2){1024u,1024u,IFS_FS_SPACE_FREE,0u};
    assert(ifs_fs_allocation_page_v2_valid(2048u,1024u,IFS_FS_OK,page,2u,1u,&next,&unknown));
    assert(next==2048u && unknown==512u);
    assert(ifs_fs_allocation_page_v2_valid(2048u,next,IFS_FS_END,page,2u,0u,&next,&unknown));
    assert(!ifs_fs_allocation_page_v2_valid(2048u,next,IFS_FS_END,page,2u,1u,&next,&unknown));
    page[0]=(IfsFsAllocationRangeV2){1u,512u,IFS_FS_SPACE_FREE,0u};
    next=0u;unknown=0u;
    assert(!ifs_fs_allocation_page_v2_valid(2048u,0u,IFS_FS_OK,page,2u,1u,&next,&unknown));
    assert(next==0u && unknown==0u);
    page[0]=(IfsFsAllocationRangeV2){0u,2049u,IFS_FS_SPACE_FREE,0u};
    assert(!ifs_fs_allocation_page_v2_valid(2048u,0u,IFS_FS_OK,page,2u,1u,&next,&unknown));
    page[0]=(IfsFsAllocationRangeV2){0u,512u,99u,0u};
    assert(!ifs_fs_allocation_page_v2_valid(2048u,0u,IFS_FS_OK,page,2u,1u,&next,&unknown));
    page[0]=(IfsFsAllocationRangeV2){0u,512u,IFS_FS_SPACE_FREE,1u};
    assert(!ifs_fs_allocation_page_v2_valid(2048u,0u,IFS_FS_OK,page,2u,1u,&next,&unknown));
    assert(!ifs_fs_allocation_page_v2_valid(2048u,0u,IFS_FS_OK,page,2u,0u,&next,&unknown));
    api.group_mask&=~IFS_FS_GROUP_BIT(IFS_FS_GROUP_ALLOCATION);
    core.header.capabilities=IFS_FS_CORE_PROBE;core.mount=NULL;core.unmount=NULL;

    host.abi_version=IFS_FS_HOST_ABI_V2;
    host.structure_bytes=sizeof(host);
    host.capabilities=IFS_FS_HOST_READ_ONLY;
    host.volume_bytes=1024u*1024u;
    host.logical_sector_bytes=512u;
    host.physical_sector_bytes=4096u;
    host.maximum_transfer_bytes=65536u;
    host.read_at=read_at;
    host.allocate=alloc;
    host.release=release;
    assert(ifs_fs_host_v2_valid(&host));
    host.monotonic_ns=clock_ns;
    assert(!ifs_fs_host_v2_valid(&host)); /* unadvertised orphan clock */
    host.monotonic_ns=NULL;
    host.realtime_ns=clock_ns;
    assert(!ifs_fs_host_v2_valid(&host)); /* opposite orphan clock */
    host.capabilities|=IFS_FS_HOST_CLOCK;
    assert(!ifs_fs_host_v2_valid(&host)); /* advertised but incomplete clocks */
    host.monotonic_ns=clock_ns;
    assert(ifs_fs_host_v2_valid(&host));
    host.capabilities&=~IFS_FS_HOST_CLOCK;
    host.monotonic_ns=NULL;host.realtime_ns=NULL;
    assert(ifs_fs_host_v2_valid(&host));
    assert(core.probe(&host,&variant)==IFS_FS_OK && variant==12u);
    assert(volume.format(&host,12u,NULL,0u)==IFS_FS_ACCESS);
    host.capabilities=IFS_FS_HOST_EXCLUSIVE|IFS_FS_HOST_DURABLE;
    assert(!ifs_fs_host_v2_valid(&host)); /* incomplete exclusive lease */
    host.write_at=write_at;
    host.flush=flush;
    assert(ifs_fs_host_v2_valid(&host));
    assert(volume.format(&host,12u,NULL,0u)==IFS_FS_OK);
    host.capabilities=IFS_FS_HOST_READ_ONLY;
    assert(!ifs_fs_host_v2_valid(&host)); /* no writes on RO lease */
    host.write_at=NULL;host.flush=NULL;
    assert(ifs_fs_host_v2_valid(&host));
    host.logical_sector_bytes=1000u;
    assert(!ifs_fs_host_v2_valid(&host)); /* invalid geometry */
    return 0;
}
