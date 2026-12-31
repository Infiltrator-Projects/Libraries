// SPDX-License-Identifier: GPL-3.0-or-later
// One C11 test consumer. The provider projects are generated after this process starts.
#define _POSIX_C_SOURCE 200809L
#include <infiltratr/datatype_loader_v1.h>
#include <infiltratr/filesystem_module_loader.h>
#include <infiltratr/temporal_calendar.h>
#include <infiltratr/temporal_clock_resource.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define CHECK(expr)                                                                                \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            fprintf(stderr, "provider host failed at %d on %s\n", __LINE__, #expr);                \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

typedef struct {
    InfiltratrDynlib handle[16];
    const IdtProviderV1 *api[16];
    size_t count;
} Modules;

/* Scan a private test directory containing only our own builds. In a real
 * application the OS must establish trust before any native code is loaded. */
static void scan(Modules *m, const char *path)
{
    DIR *dir = opendir(path);
    struct dirent *entry;
    CHECK(dir);
    while ((entry = readdir(dir)) != NULL) {
        const size_t len = strlen(entry->d_name);
        char file[4096];
        struct stat st;
        int n;
        if (entry->d_name[0] == '.' || len < 4 || strcmp(entry->d_name + len - 3, ".so")) continue;
        n = snprintf(file, sizeof(file), "%s/%s", path, entry->d_name);
        CHECK(n > 0 && (size_t)n < sizeof(file));
        if (lstat(file, &st) || !S_ISREG(st.st_mode)) continue;
        CHECK(m->count < 16);
        if (!infiltratr_dynlib_open(&m->handle[m->count], file)) continue;
        m->api[m->count] = idt_inspect_loaded_v1(&m->handle[m->count]);
        if (m->api[m->count])
            ++m->count;
        else
            infiltratr_dynlib_close(&m->handle[m->count]);
    }
    CHECK(!closedir(dir));
}
static void unload(Modules *m)
{
    while (m->count) {
        --m->count;
        m->api[m->count] = NULL;
        infiltratr_dynlib_close(&m->handle[m->count]);
        CHECK(!infiltratr_dynlib_is_open(&m->handle[m->count]));
    }
}

typedef struct {
    uint8_t data[2048];
    size_t used;
} Buffer;
static int read_bytes(void *ctx, uint64_t offset, void *out, size_t bytes)
{
    Buffer *b = ctx;
    if (offset > b->used || bytes > b->used - offset) return IDT_LIMIT;
    memcpy(out, b->data + offset, bytes);
    return IDT_OK;
}
static int append(void *ctx, const void *bytes, size_t size)
{
    Buffer *b = ctx;
    if (size > sizeof(b->data) - b->used) return IDT_LIMIT;
    memcpy(b->data + b->used, bytes, size);
    b->used += size;
    return IDT_OK;
}
static IdtSourceV1 source(Buffer *b)
{
    IdtSourceV1 src = {sizeof(src), IDT_ABI_V1, b, b->used, read_bytes};
    return src;
}
static IdtSinkV1 sink(Buffer *b)
{
    IdtSinkV1 out = {sizeof(out), IDT_ABI_V1, b, sizeof(b->data) - b->used, append};
    return out;
}
static int preview(const IdtGroupV1 *group)
{
    return ((const IdtImageV1 *)group)->decode != NULL;
}
static int expand(const IdtGroupV1 *group)
{
    return ((const IdtCompressionV1 *)group)->expand != NULL;
}
static int extract(const IdtGroupV1 *group)
{
    return ((const IdtArchiveV1 *)group)->extract != NULL;
}
static int picture(void *ctx, const IdtPictureV1 *value)
{
    if (!idt_picture_valid_v1(value, 1, 1)) return IDT_CORRUPT;
    return append(ctx, value->rgba, 4);
}
static int select_for(Modules *m, Buffer *data, uint32_t kind, IdtAcceptV1 accepts,
                      const IdtProviderV1 **result)
{
    return idt_select_v1(m->api, m->count, kind, accepts, data->data, data->used, data->used,
                         result);
}

static int bad_score(const uint8_t *v, size_t n, uint64_t length)
{
    (void)v;
    (void)n;
    (void)length;
    return 101;
}
static int weak_score(const uint8_t *v, size_t n, uint64_t length)
{
    (void)v;
    (void)n;
    (void)length;
    return 1;
}
static const IdtGroupV1 *invalid_group(uint32_t id, uint32_t version)
{
    static const IdtGroupV1 short_table = {sizeof(IdtGroupV1), IDT_ABI_V1, IDT_IMAGE};
    (void)id;
    (void)version;
    return &short_table;
}
static void rejection_checks(const IdtProviderV1 *known, Buffer *input)
{
    IdtProviderV1 candidate = *known;
    const IdtProviderV1 *choices[] = {&candidate, known};
    const IdtProviderV1 *selected = NULL;
    candidate.struct_size = sizeof(candidate) - 1;
    CHECK(!idt_group_v1(&candidate, IDT_IMAGE));
    candidate = *known;
    candidate.abi_version++;
    CHECK(!idt_provider_valid_v1(&candidate));
    candidate = *known;
    candidate.id = "bad/id";
    CHECK(!idt_provider_valid_v1(&candidate));
    candidate = *known;
    candidate.query = invalid_group;
    CHECK(!idt_group_v1(&candidate, IDT_IMAGE));
    candidate = *known;
    candidate.probe = bad_score;
    CHECK(idt_select_v1(choices, 1, IDT_IMAGE, preview, input->data, input->used, input->used,
                        &selected) == IDT_NO_MATCH &&
          !selected);
    candidate.id = "lower-score";
    candidate.probe = weak_score;
    CHECK(idt_select_v1(choices, 2, IDT_IMAGE, preview, input->data, input->used, input->used,
                        &selected) == IDT_OK &&
          selected == known);
    CHECK(idt_select_v1(choices, 2, IDT_IMAGE, preview, input->data, input->used, 0, &selected) ==
              IDT_INVALID &&
          !selected);
    CHECK(idt_select_v1(choices, 2, IDT_IMAGE, preview, input->data, IDT_PROBE_MAX_V1 + 1,
                        IDT_PROBE_MAX_V1 + 1, &selected) == IDT_INVALID &&
          !selected);
}

static void check_image(Modules *m, Buffer *input, int expected)
{
    const IdtProviderV1 *p = NULL;
    CHECK(select_for(m, input, IDT_IMAGE, preview, &p) == expected);
    if (expected == IDT_OK) {
        const IdtImageV1 *ops = (const IdtImageV1 *)idt_group_v1(p, IDT_IMAGE);
        IdtSourceV1 in = source(input);
        Buffer pixels = {{0}, 0};
        CHECK(ops && !ops->decode(NULL, &in, 1, 1, picture, &pixels));
        CHECK(pixels.used == 4 && !memcmp(pixels.data, "ABCD", 4));
        CHECK(idt_read_v1(&in, UINT64_MAX, pixels.data, 1) == IDT_LIMIT);
        CHECK(!idt_group_v1(p, IDT_AUDIO));
        rejection_checks(p, input);
    } else
        CHECK(!p);
}

static void check_layers(Modules *m, Buffer *input)
{
    const IdtProviderV1 *p;
    Buffer decoded = {{0}, 0}, member = {{0}, 0};
    IdtSourceV1 in = source(input);
    IdtSinkV1 out = sink(&decoded);
    CHECK(select_for(m, input, IDT_COMPRESSION, expand, &p) == IDT_OK);
    const IdtCompressionV1 *compression =
        (const IdtCompressionV1 *)idt_group_v1(p, IDT_COMPRESSION);
    CHECK(compression && !compression->expand(NULL, &in, &out));
    CHECK(select_for(m, &decoded, IDT_ARCHIVE, extract, &p) == IDT_OK);
    const IdtArchiveV1 *archive = (const IdtArchiveV1 *)idt_group_v1(p, IDT_ARCHIVE);
    in = source(&decoded);
    out = sink(&member);
    CHECK(archive && !archive->extract(NULL, &in, 0, &out));
    check_image(m, &member, IDT_OK);
}

static void check_existing(char **paths)
{
    InfiltratrDynlib library = INFILTRATR_DYNLIB_INIT;
    const IfsFsModuleApiV2 *api = NULL;
    InfiltratrTemporalClockModule *clock = infiltratr_temporal_clock_module_open(paths[0]);
    InfiltratrTemporalCalendarModule *calendar = infiltratr_temporal_calendar_module_open(paths[1]);
    InfiltratrTemporalCalendarFields fields;
    char text[16];
    size_t used = 0;
    CHECK(clock && calendar);
    CHECK(!infiltratr_temporal_clock_module_open(paths[1]));
    CHECK(!infiltratr_temporal_calendar_module_open(paths[0]));
    CHECK(infiltratr_temporal_clock_format(clock, "en", 1234567, 0, false, false, 0, 0, text,
                                           sizeof(text), &used));
    CHECK(used == 1 && !strcmp(text, "1"));
    CHECK(infiltratr_temporal_calendar_fields_from_jdn(calendar, 123, &fields));
    CHECK(fields.year == 1 && fields.month == 3 && fields.day == 4);
    CHECK(infiltratr_dynlib_open(&library, paths[2]));
    CHECK(!idt_inspect_loaded_v1(&library));
    CHECK(infiltratr_filesystem_module_inspect_loaded_v2(&library, paths[3], &api));
    CHECK(api && api->group_mask == IFS_FS_GROUP_BIT(IFS_FS_GROUP_CORE));
    infiltratr_dynlib_close(&library);
    infiltratr_temporal_clock_module_free(clock);
    infiltratr_temporal_calendar_module_free(calendar);
}

int main(int argc, char **argv)
{
    if (argc == 5) {
        check_existing(argv + 1);
        puts("Passed existing Common calendar, clock and filesystem loaders");
        return 0;
    }
    CHECK(argc == 3);
    puts("ready");
    fflush(stdout);
    for (;;) {
        char action[32];
        Modules m = {0};
        Buffer input = {{0}, 0};
        FILE *file;
        if (!fgets(action, sizeof(action), stdin)) break;
        file = fopen(argv[2], "rb");
        CHECK(file);
        input.used = fread(input.data, 1, sizeof(input.data), file);
        CHECK(feof(file) && !ferror(file) && !fclose(file));
        scan(&m, argv[1]);
        if (!strcmp(action, "layers\n"))
            check_layers(&m, &input);
        else if (!strcmp(action, "missing\n"))
            check_image(&m, &input, IDT_NO_MATCH);
        else if (!strcmp(action, "ambiguous\n"))
            check_image(&m, &input, IDT_AMBIGUOUS);
        else {
            CHECK(!strcmp(action, "preview\n"));
            check_image(&m, &input, IDT_OK);
        }
        unload(&m);
        puts("ok");
        fflush(stdout);
    }
    return ferror(stdin) ? 1 : 0;
}
