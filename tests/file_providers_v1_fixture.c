// SPDX-License-Identifier: GPL-3.0-or-later
/* One byte drives five independent tables in the same test module. */
#include <infiltratr/file_providers_v1.h>
#include <infiltratr/graphics.h>
#include <stdlib.h>

typedef struct {
    uint8_t value;
    bool done;
} Reader;

static int32_t probe(const InfiltratrFileSourceV1 *source)
{
    if (!source || !source->read_at) return INFILTRATR_FILE_INVALID;
    return source->size_bytes == 1 ? INFILTRATR_FILE_OK : INFILTRATR_FILE_NO_MATCH;
}

static int32_t open_reader(const InfiltratrFileSourceV1 *source, void **out)
{
    int32_t result = probe(source);
    Reader *reader;
    if (!out) return INFILTRATR_FILE_INVALID;
    *out = NULL;
    if (result) return result;
    reader = malloc(sizeof(*reader));
    if (!reader) return INFILTRATR_FILE_NO_MEMORY;
    result = source->read_at(source->context, 0, &reader->value, 1);
    if (result) {
        free(reader);
        return result;
    }
    reader->done = false;
    *out = reader;
    return INFILTRATR_FILE_OK;
}

static int32_t open_image(const InfiltratrFileSourceV1 *s, void **r, InfiltratrImageInfoV1 *info)
{
    const InfiltratrImageInfoV1 image = {{1, 1}, 1, 8, 0};
    int32_t result = open_reader(s, r);
    if (!result) *info = image;
    return result;
}

static int32_t render(void *r, InfiltratrSurface *dst)
{
    const Reader *reader = r;
    if (!dst || !dst->pixels || dst->width != 1 || dst->height != 1 || !dst->pixel_count)
        return INFILTRATR_FILE_INVALID;
    dst->pixels[0] = UINT32_C(0xff000000) | reader->value;
    return INFILTRATR_FILE_OK;
}

static int32_t open_video(const InfiltratrFileSourceV1 *s, void **r, InfiltratrVideoInfoV1 *info)
{
    const InfiltratrVideoInfoV1 video = {{1, 1}, 40000, 1, 25, 1};
    int32_t result = open_reader(s, r);
    if (!result) *info = video;
    return result;
}

static int32_t frame(void *r, InfiltratrSurface *dst, uint64_t *start, uint64_t *duration)
{
    Reader *reader = r;
    int32_t result;
    if (reader->done) return INFILTRATR_FILE_END;
    result = render(r, dst);
    if (result) return result;
    *start = 0;
    *duration = 40000;
    reader->done = true;
    return INFILTRATR_FILE_OK;
}

static int32_t open_audio(const InfiltratrFileSourceV1 *s, void **r, InfiltratrAudioInfoV1 *info)
{
    const InfiltratrAudioInfoV1 audio = {8000, 1, 32, 1};
    int32_t result = open_reader(s, r);
    if (!result) *info = audio;
    return result;
}

static int32_t sound(void *r, int32_t *samples, size_t capacity, size_t *count, uint64_t *start)
{
    Reader *reader = r;
    if (!capacity) return INFILTRATR_FILE_INVALID;
    *count = 0;
    if (reader->done) return INFILTRATR_FILE_END;
    samples[0] = reader->value;
    *count = 1;
    *start = 0;
    reader->done = true;
    return INFILTRATR_FILE_OK;
}

static int32_t list(void *r, uint64_t index, InfiltratrArchiveMemberV1 *out)
{
    const InfiltratrArchiveMemberV1 member = {NULL, NULL, INFILTRATR_MEMBER_FILE, 1, 1};
    (void)r;
    if (index) return INFILTRATR_FILE_END;
    *out = member;
    return INFILTRATR_FILE_OK;
}

static int32_t extract(void *r, uint64_t index, const InfiltratrFileSinkV1 *sink)
{
    const Reader *reader = r;
    if (index) return INFILTRATR_FILE_END;
    return sink->write_at(sink->context, 0, &reader->value, 1);
}

static int32_t open_document(const InfiltratrFileSourceV1 *s, void **r, uint32_t *pages)
{
    int32_t result = open_reader(s, r);
    if (!result) *pages = 1;
    return result;
}

static int32_t page_size(void *r, uint32_t page, InfiltratrPictureSizeV1 *size)
{
    (void)r;
    if (page) return INFILTRATR_FILE_END;
    size->width = size->height = 1;
    return INFILTRATR_FILE_OK;
}

static int32_t render_page(void *r, uint32_t page, InfiltratrSurface *dst)
{
    return page ? INFILTRATR_FILE_END : render(r, dst);
}

#define COMMON(type, version, opener) \
    .struct_size = sizeof(type), .abi_version = (version), .id = "test-byte", \
    .name = "Test byte", .extensions = "", .probe = probe, .open = (opener), .close = free

const InfiltratrImageProviderV1 *infiltratr_image_provider_v1(void)
{
    static const InfiltratrImageProviderV1 api = {
        COMMON(InfiltratrImageProviderV1, INFILTRATR_IMAGE_PROVIDER_ABI, open_image),
        .render = render, .thumbnail = render
    };
    return &api;
}

const InfiltratrVideoProviderV1 *infiltratr_video_provider_v1(void)
{
    static const InfiltratrVideoProviderV1 api = {
        COMMON(InfiltratrVideoProviderV1, INFILTRATR_VIDEO_PROVIDER_ABI, open_video),
        .read_frame = frame
    };
    return &api;
}

const InfiltratrAudioProviderV1 *infiltratr_audio_provider_v1(void)
{
    static const InfiltratrAudioProviderV1 api = {
        COMMON(InfiltratrAudioProviderV1, INFILTRATR_AUDIO_PROVIDER_ABI, open_audio),
        .read_audio = sound
    };
    return &api;
}

const InfiltratrArchiveProviderV1 *infiltratr_archive_provider_v1(void)
{
    static const InfiltratrArchiveProviderV1 api = {
        COMMON(InfiltratrArchiveProviderV1, INFILTRATR_ARCHIVE_PROVIDER_ABI, open_reader),
        .list = list, .extract = extract
    };
    return &api;
}

const InfiltratrDocumentProviderV1 *infiltratr_document_provider_v1(void)
{
    static const InfiltratrDocumentProviderV1 api = {
        COMMON(InfiltratrDocumentProviderV1, INFILTRATR_DOCUMENT_PROVIDER_ABI, open_document),
        .page_size = page_size, .render = render_page
    };
    return &api;
}
