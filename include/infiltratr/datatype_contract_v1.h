/* SPDX-License-Identifier: GPL-3.0-or-later
 * Portable contract helpers. Hosts choose trusted directories and own module
 * lifetime. This header needs neither an OS loader nor a format registry. */
#ifndef INFILTRATR_DATATYPE_CONTRACT_V1_H
#define INFILTRATR_DATATYPE_CONTRACT_V1_H

#include <infiltratr/datatype_v1.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline int idt_job_status_v1(const IdtJobV1 *job)
{
    if (!job) return IDT_OK;
    if (job->struct_size < sizeof(*job) || job->abi_version != IDT_ABI_V1 ||
        (!job->allocate != !job->release))
        return IDT_INVALID;
    return job->cancelled && job->cancelled(job->context) ? IDT_CANCELLED : IDT_OK;
}

static inline int idt_read_v1(const IdtSourceV1 *s, uint64_t offset, void *bytes, size_t count)
{
    if (!s || s->struct_size < sizeof(*s) || s->abi_version != IDT_ABI_V1 || !s->read_at ||
        (count && !bytes))
        return IDT_INVALID;
    if (offset > s->length || count > s->length - offset) return IDT_LIMIT;
    return count ? s->read_at(s->context, offset, bytes, count) : IDT_OK;
}

static inline int idt_write_v1(IdtSinkV1 *s, const void *bytes, size_t count)
{
    int result;
    if (!s || s->struct_size < sizeof(*s) || s->abi_version != IDT_ABI_V1 || !s->write ||
        (count && !bytes))
        return IDT_INVALID;
    if (count > s->remaining) return IDT_LIMIT;
    if (!count) return IDT_OK;
    result = s->write(s->context, bytes, count);
    if (result == IDT_OK) s->remaining -= count;
    return result;
}

static inline int idt_picture_valid_v1(const IdtPictureV1 *p, uint32_t width, uint32_t height)
{
    if (!p || p->struct_size < sizeof(*p) || p->abi_version != IDT_ABI_V1 || !p->width ||
        !p->height || p->width > width || p->height > height || !p->rgba ||
        p->width > p->stride / 4u)
        return 0;
    return p->height <= p->bytes / p->stride;
}

static inline int idt_id_valid_v1(const char *id)
{
    size_t i;
    if (!id) return 0;
    for (i = 0; i <= IDT_ID_MAX_V1; ++i) {
        char c = id[i];
        if (!c) return i && id[i - 1] != '-';
        if ((c < 'a' || c > 'z') && (c < '0' || c > '9') && !(c == '-' && i && id[i - 1] != '-'))
            return 0;
    }
    return 0;
}

static inline int idt_label_valid_v1(const char *text, int allow_empty)
{
    size_t i;
    if (!text) return 0;
    for (i = 0; i < 256u; ++i) {
        unsigned char c = (unsigned char)text[i];
        if (!c) return i != 0u || allow_empty;
        if (c < 32u || c == 127u) return 0;
    }
    return 0;
}

static inline int idt_provider_valid_v1(const IdtProviderV1 *p)
{
    return p && p->struct_size >= sizeof(*p) && p->abi_version == IDT_ABI_V1 &&
           idt_id_valid_v1(p->id) && idt_label_valid_v1(p->display_name, 0) &&
           idt_label_valid_v1(p->media_type, 0) && idt_label_valid_v1(p->extensions, 1) &&
           p->probe && p->query;
}

/* Fields in a longer record retain their original meaning. An old host only
 * uses the prefix it knows. Unsupported and empty groups are not selectable. */
static inline const IdtGroupV1 *idt_group_v1(const IdtProviderV1 *p, uint32_t family)
{
    const IdtGroupV1 *h;
    if (!idt_provider_valid_v1(p)) return NULL;
    h = p->query(family, IDT_ABI_V1);
    if (!h || h->struct_size < sizeof(*h) || h->family != family || h->abi_version != IDT_ABI_V1)
        return NULL;
    switch (family) {
    case IDT_IMAGE: {
        const IdtImageV1 *t = (const IdtImageV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->decode || t->encode) ? h : NULL;
    }
    case IDT_VIDEO: {
        const IdtVideoV1 *t = (const IdtVideoV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->frame || t->encode) ? h : NULL;
    }
    case IDT_AUDIO: {
        const IdtAudioV1 *t = (const IdtAudioV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->decode || t->encode) ? h : NULL;
    }
    case IDT_CONTAINER: {
        const IdtContainerV1 *t = (const IdtContainerV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->tracks || t->packets || t->mux) ? h : NULL;
    }
    case IDT_ARCHIVE: {
        const IdtArchiveV1 *t = (const IdtArchiveV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->list || t->extract || t->create) ? h : NULL;
    }
    case IDT_COMPRESSION: {
        const IdtCompressionV1 *t = (const IdtCompressionV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->expand || t->compress) ? h : NULL;
    }
    case IDT_DOCUMENT: {
        const IdtDocumentV1 *t = (const IdtDocumentV1 *)h;
        return h->struct_size >= sizeof(*t) && (t->pages || t->render || t->text) ? h : NULL;
    }
    default:
        return NULL;
    }
}

/* The caller can require a particular operation within a family. Example:
 * an encoder alone must never win a request for an image preview. */
typedef int (*IdtAcceptV1)(const IdtGroupV1 *);

static inline int idt_select_v1(const IdtProviderV1 *const *providers, size_t count,
                                uint32_t family, IdtAcceptV1 accept, const uint8_t *prefix,
                                size_t size, uint64_t stream_bytes, const IdtProviderV1 **out)
{
    const IdtProviderV1 *winner = NULL;
    int best = 0, tied = 0;
    size_t i;
    if (!out) return IDT_INVALID;
    *out = NULL;
    if ((!providers && count) || (!prefix && size) || size > IDT_PROBE_MAX_V1 ||
        size > stream_bytes || !accept)
        return IDT_INVALID;
    for (i = 0; i < count; ++i) {
        const IdtProviderV1 *candidate = providers[i];
        const IdtGroupV1 *group = idt_group_v1(candidate, family);
        int score;
        if (!group || !accept(group)) continue;
        score = candidate->probe(prefix, size, stream_bytes);
        if (score < 1 || score > 100 || score < best) continue;
        if (score == best) {
            tied = 1;
            continue;
        }
        best = score;
        winner = candidate;
        tied = 0;
    }
    if (!winner) return IDT_NO_MATCH;
    if (tied) return IDT_AMBIGUOUS;
    *out = winner;
    return IDT_OK;
}

#ifdef __cplusplus
}
#endif
#endif
