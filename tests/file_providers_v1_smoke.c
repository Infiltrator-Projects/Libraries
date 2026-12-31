// SPDX-License-Identifier: GPL-3.0-or-later
#include <infiltratr/dynlib.h>
#include <infiltratr/file_providers_v1.h>
#include <infiltratr/graphics.h>
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "file provider check failed at line %d: %s\n", __LINE__, #x); \
    return 1; \
} } while (0)

static int32_t read_byte(void *context, uint64_t offset, void *data, size_t count)
{
    if (!context) return INFILTRATR_FILE_CANCELLED;
    if (offset || count != 1) return INFILTRATR_FILE_LIMIT;
    *(uint8_t *)data = *(const uint8_t *)context;
    return INFILTRATR_FILE_OK;
}

static int32_t write_byte(void *context, uint64_t offset, const void *data, size_t count)
{
    if (!context || offset || count != 1) return INFILTRATR_FILE_LIMIT;
    *(uint8_t *)context = *(const uint8_t *)data;
    return INFILTRATR_FILE_OK;
}

/* Check each symbol and table separately. Never change the module's own data. */
#define LOAD(type, symbol, valid, required, api) \
    const Infiltratr##type##ProviderV1 *api; \
    do { \
        Infiltratr##type##ProviderEntryV1 entry = NULL; \
        Infiltratr##type##ProviderV1 copy; \
        CHECK(infiltratr_dynlib_symbol(&library, symbol, &entry, sizeof(entry)) && entry); \
        api = entry(); \
        CHECK(valid(api) && api == entry() && !valid(NULL)); \
        CHECK(api->probe(&input) == INFILTRATR_FILE_OK); \
        CHECK(api->probe(&empty) == INFILTRATR_FILE_NO_MATCH); \
        copy = *api; \
        copy.struct_size = offsetof(Infiltratr##type##ProviderV1, repair); \
        CHECK(!valid(&copy)); \
        copy = *api; copy.abi_version++; CHECK(!valid(&copy)); \
        copy = *api; copy.id = ""; CHECK(!valid(&copy)); \
        copy = *api; copy.open = NULL; CHECK(!valid(&copy)); \
        copy = *api; copy.required = NULL; CHECK(!valid(&copy)); \
        copy = *api; copy.struct_size++; CHECK(valid(&copy)); \
    } while (0)

int main(void)
{
    InfiltratrDynlib library = INFILTRATR_DYNLIB_INIT;
    uint8_t original = 42, extracted = 0;
    InfiltratrFileSourceV1 input = {&original, 1, read_byte, NULL};
    const InfiltratrFileSourceV1 empty = {&original, 0, read_byte, NULL};
    InfiltratrFileSinkV1 output = {&extracted, write_byte, NULL};
    InfiltratrImageInfoV1 picture;
    InfiltratrVideoInfoV1 movie;
    InfiltratrAudioInfoV1 sound;
    InfiltratrArchiveMemberV1 member;
    InfiltratrPictureSizeV1 size;
    uint32_t pixel = 0, pages = 0;
    InfiltratrSurface surface = {1, 1, 1, &pixel};
    uint64_t start = 1, duration = 0;
    int32_t sample = 0;
    size_t frames = 0;
    void *reader = NULL;
    void *second = NULL;

    CHECK(infiltratr_dynlib_open(&library, FILE_PROVIDERS_FIXTURE));
    LOAD(Image, INFILTRATR_IMAGE_PROVIDER_SYMBOL, infiltratr_image_provider_v1_valid, render, image);
    LOAD(Video, INFILTRATR_VIDEO_PROVIDER_SYMBOL, infiltratr_video_provider_v1_valid, read_frame, video);
    LOAD(Audio, INFILTRATR_AUDIO_PROVIDER_SYMBOL, infiltratr_audio_provider_v1_valid, read_audio, audio);
    LOAD(Archive, INFILTRATR_ARCHIVE_PROVIDER_SYMBOL, infiltratr_archive_provider_v1_valid, extract, archive);
    LOAD(Document, INFILTRATR_DOCUMENT_PROVIDER_SYMBOL, infiltratr_document_provider_v1_valid, page_size, document);

    input.context = NULL;
    CHECK(image->open(&input, &reader, &picture) == INFILTRATR_FILE_CANCELLED && !reader);
    input.context = &original;
    CHECK(!image->open(&input, &reader, &picture) && reader);
    CHECK(picture.size.width == 1 && picture.size.height == 1);
    CHECK(image->render(reader, NULL) == INFILTRATR_FILE_INVALID);
    CHECK(!image->render(reader, &surface) && pixel == UINT32_C(0xff00002a));
    CHECK(!image->write && image->thumbnail && !image->thumbnail(reader, &surface));
    image->close(reader);

    CHECK(!video->open(&input, &reader, &movie) && reader);
    CHECK(!video->open(&input, &second, &movie) && second && second != reader);
    CHECK(!video->read_frame(reader, &surface, &start, &duration));
    CHECK(!start && duration == 40000 && duration == movie.duration_us);
    CHECK(video->read_frame(reader, &surface, &start, &duration) == INFILTRATR_FILE_END);
    CHECK(!video->read_frame(second, &surface, &start, &duration));
    video->close(second);
    video->close(reader);

    CHECK(!audio->open(&input, &reader, &sound) && reader);
    CHECK(sound.rate_hz == 8000 && sound.channels == 1);
    CHECK(!audio->read_audio(reader, &sample, 1, &frames, &start));
    CHECK(sample == original && frames == 1 && !start);
    CHECK(audio->read_audio(reader, &sample, 1, &frames, &start) == INFILTRATR_FILE_END && !frames);
    audio->close(reader);

    CHECK(!archive->open(&input, &reader) && reader);
    CHECK(!archive->list(reader, 0, &member) && !member.path && member.size_bytes == 1);
    CHECK(member.kind == INFILTRATR_MEMBER_FILE && !archive->create);
    CHECK(archive->list(reader, 1, &member) == INFILTRATR_FILE_END);
    output.context = NULL;
    CHECK(archive->extract(reader, 0, &output) == INFILTRATR_FILE_LIMIT);
    output.context = &extracted;
    CHECK(!archive->extract(reader, 0, &output) && extracted == original);
    archive->close(reader);

    CHECK(!document->open(&input, &reader, &pages) && reader && pages == 1);
    CHECK(!document->page_size(reader, 0, &size) && size.width == 1 && size.height == 1);
    CHECK(document->render(reader, 1, &surface) == INFILTRATR_FILE_END);
    pixel = 0;
    CHECK(!document->render(reader, 0, &surface) && pixel == UINT32_C(0xff00002a));
    document->close(reader);
    infiltratr_dynlib_close(&library);
    CHECK(!infiltratr_dynlib_is_open(&library));
    puts("Passed five independent file provider v1 tables from one module");
    return 0;
}
