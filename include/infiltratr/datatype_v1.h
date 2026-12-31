/* SPDX-License-Identifier: GPL-3.0-or-later
 * Infiltratr DataTypes. C11 ABI, also usable from freestanding C++20.
 * Providers own formats. Hosts own resources, limits, policy and publication.
 * All pointers are borrowed. No exceptions, allocator or OS handles cross the ABI.
 */
#ifndef INFILTRATR_DATATYPE_V1_H
#define INFILTRATR_DATATYPE_V1_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IDT_ABI_V1 1u
#define IDT_EXPORT_V1 "infiltratr_datatype_provider_v1"
#define IDT_DIRECTORY_V1 "/System/Resources/DataTypes"
#define IDT_PROBE_MAX_V1 65536u
#define IDT_ID_MAX_V1 63u

/* Stable interface numbers. New formats require no number assignment. */
#define IDT_IMAGE 1u
#define IDT_VIDEO 2u
#define IDT_AUDIO 3u
#define IDT_CONTAINER 4u
#define IDT_ARCHIVE 5u
#define IDT_COMPRESSION 6u
#define IDT_DOCUMENT 7u

#define IDT_OK 0
#define IDT_DONE 1
#define IDT_INVALID (-1)
#define IDT_UNSUPPORTED (-2)
#define IDT_CORRUPT (-3)
#define IDT_LIMIT (-4)
#define IDT_IO (-5)
#define IDT_CANCELLED (-6)
#define IDT_MEMORY (-7)
#define IDT_AMBIGUOUS (-8)
#define IDT_NO_MATCH (-9)

/* The host may pass NULL for a job if no optional services are available.
 * Allocations belong to one job. Release all of them before returning.
 * The host enforces aggregate limits and can refuse an allocation. */
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    void *context;
    int (*cancelled)(void *);
    void (*progress)(void *, uint64_t done, uint64_t total);
    void *(*allocate)(void *, size_t bytes);
    void (*release)(void *, void *);
} IdtJobV1;

/* Random access, exact reads. The same shape works for memory, members,
 * bounded file regions and packet streams materialised by the host. */
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    void *context;
    uint64_t length;
    int (*read_at)(void *, uint64_t offset, void *bytes, size_t count);
} IdtSourceV1;

/* Calls append exactly count bytes or fail. The host independently checks
 * its limit and discards any staged result after unsuccessful completion. */
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    void *context;
    uint64_t remaining;
    int (*write)(void *, const void *bytes, size_t count);
} IdtSinkV1;

typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    uint32_t family;
} IdtGroupV1;

/* Every provider exports one entry function returning this immutable table.
 * probe: 0 no match, 1..100 confidence, negative failure. It sees a prefix,
 * its actual size and the whole stream length. Extensions are hints only.
 * query: exact interface major or NULL. The header is the first member of
 * the returned typed table. A NULL operation is never an advertised ability. */
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    const char *id;
    const char *display_name;
    const char *media_type;
    const char *extensions; /* space-separated, no leading dots, may be empty */
    int (*probe)(const uint8_t *prefix, size_t size, uint64_t stream_bytes);
    const IdtGroupV1 *(*query)(uint32_t family, uint32_t abi_version);
} IdtProviderV1;

typedef const IdtProviderV1 *(*IdtEntryV1)(void);

/* Neutral data passed to callbacks is valid only for the duration of the
 * callback. Return the callback's nonzero status unchanged. Image and video
 * output is straight-alpha RGBA8, top row first. Times are microseconds. */
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    uint32_t width, height;
    size_t stride, bytes;
    const uint8_t *rgba;
} IdtPictureV1;
typedef int (*IdtPictureConsumerV1)(void *, const IdtPictureV1 *);

typedef struct {
    IdtGroupV1 header;
    int (*decode)(const IdtJobV1 *, const IdtSourceV1 *, uint32_t max_width, uint32_t max_height,
                  IdtPictureConsumerV1, void *);
    int (*encode)(const IdtJobV1 *, const IdtPictureV1 *, IdtSinkV1 *);
} IdtImageV1;

typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    int64_t time_us;
    uint64_t duration_us;
    IdtPictureV1 picture;
} IdtFrameV1;
typedef int (*IdtFrameConsumerV1)(void *, const IdtFrameV1 *);

typedef struct {
    IdtGroupV1 header;
    int (*frame)(const IdtJobV1 *, const IdtSourceV1 *, int64_t time_us, uint32_t max_width,
                 uint32_t max_height, IdtFrameConsumerV1, void *);
    int (*encode)(const IdtJobV1 *, const IdtFrameV1 *, size_t count, IdtSinkV1 *);
} IdtVideoV1;

typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    uint32_t rate_hz, channels;
    uint64_t first_frame;
    size_t frames;
    const int32_t *samples; /* interleaved signed full-scale PCM, native byte order */
} IdtSoundV1;
typedef int (*IdtSoundConsumerV1)(void *, const IdtSoundV1 *);

typedef struct {
    IdtGroupV1 header;
    int (*decode)(const IdtJobV1 *, const IdtSourceV1 *, uint64_t first_frame, size_t max_frames,
                  IdtSoundConsumerV1, void *);
    int (*encode)(const IdtJobV1 *, const IdtSoundV1 *, IdtSinkV1 *);
} IdtAudioV1;

typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    uint32_t index;
    const char *media_type;
    const char *codec;                /* stream codec identifier supplied by the container */
    const IdtSourceV1 *configuration; /* optional decoder configuration */
} IdtTrackV1;
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    uint32_t track;
    int64_t presentation_us, decode_us;
    uint64_t duration_us;
    uint32_t key_frame;
    const IdtSourceV1 *data;
} IdtPacketV1;
typedef int (*IdtTrackConsumerV1)(void *, const IdtTrackV1 *);
typedef int (*IdtPacketConsumerV1)(void *, const IdtPacketV1 *);

typedef struct {
    IdtGroupV1 header;
    int (*tracks)(const IdtJobV1 *, const IdtSourceV1 *, IdtTrackConsumerV1, void *);
    int (*packets)(const IdtJobV1 *, const IdtSourceV1 *, uint32_t track, int64_t start_us,
                   IdtPacketConsumerV1, void *);
    int (*mux)(const IdtJobV1 *, const IdtTrackV1 *, size_t tracks, const IdtPacketV1 *,
               size_t packets, IdtSinkV1 *);
} IdtContainerV1;

#define IDT_REGULAR 1u
#define IDT_DIRECTORY 2u
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    uint64_t index, length;
    uint32_t kind;
    const char *path; /* relative UTF-8, never a destination on the host */
} IdtMemberV1;
typedef int (*IdtMemberConsumerV1)(void *, const IdtMemberV1 *);
typedef struct {
    size_t struct_size;
    uint32_t abi_version;
    IdtMemberV1 member;
    const IdtSourceV1 *data; /* NULL for a directory */
} IdtItemV1;

typedef struct {
    IdtGroupV1 header;
    int (*list)(const IdtJobV1 *, const IdtSourceV1 *, IdtMemberConsumerV1, void *);
    int (*extract)(const IdtJobV1 *, const IdtSourceV1 *, uint64_t index, IdtSinkV1 *);
    int (*create)(const IdtJobV1 *, const IdtItemV1 *, size_t count, IdtSinkV1 *);
} IdtArchiveV1;

typedef struct {
    IdtGroupV1 header;
    int (*expand)(const IdtJobV1 *, const IdtSourceV1 *, IdtSinkV1 *);
    int (*compress)(const IdtJobV1 *, const IdtSourceV1 *, IdtSinkV1 *);
} IdtCompressionV1;

typedef struct {
    IdtGroupV1 header;
    int (*pages)(const IdtJobV1 *, const IdtSourceV1 *, uint32_t *count);
    int (*render)(const IdtJobV1 *, const IdtSourceV1 *, uint32_t page, uint32_t max_width,
                  uint32_t max_height, IdtPictureConsumerV1, void *);
    int (*text)(const IdtJobV1 *, const IdtSourceV1 *, uint32_t page, IdtSinkV1 *utf8);
} IdtDocumentV1;

#ifdef __cplusplus
}
#endif
#endif
