<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# File provider ABIs v1

A provider offers jobs. Each function specifies its input, the result it returns and what happens when it fails. The same call has the same meaning regardless of who makes it. A single `.so` may offer many functions and export more than one of the tables below.

## Job inventory

| Specification | Functions | Main results |
|---|---:|---|
| Images v1 | 13 | Pictures, regions, frames and encoded image data |
| Video v1 | 14 | Timed pictures, individual frames, clips and encoded video |
| Audio v1 | 15 | Sound samples, cue points, peaks, clips and encoded audio |
| Archives v1 | 16 | Member details, member bytes and new or revised archives |
| Documents v1 | 15 | Page details, pictures, text, search results and assembled documents |

Counts include the seven common functions in each table. The [public header](../include/infiltratr/file_providers_v1.h) defines the argument types and field order. Format implementations live in their own modules.

## Entry points

| Interface | C symbol | Table validator |
|---|---|---|
| Images | `infiltratr_image_provider_v1` | `infiltratr_image_provider_v1_valid` |
| Video | `infiltratr_video_provider_v1` | `infiltratr_video_provider_v1_valid` |
| Audio | `infiltratr_audio_provider_v1` | `infiltratr_audio_provider_v1_valid` |
| Archives | `infiltratr_archive_provider_v1` | `infiltratr_archive_provider_v1_valid` |
| Documents | `infiltratr_document_provider_v1` | `infiltratr_document_provider_v1_valid` |

Resolve each requested symbol independently using the corresponding `INFILTRATR_*_PROVIDER_SYMBOL` constant and typed entry function. Call the entry, validate its returned table, then check the pointer for the desired optional job. The [interoperability test](../tests/file_providers_v1_smoke.c) exercises all five exports from a single test module.

## Seven jobs shared by the five specifications

Each table contains these function pointers directly. There is no separate provider for them.

| Function | Input | Result |
|---|---|---|
| `probe` | Readable bytes | Recognised, no match or read error. Examine content without modifying it |
| `open` | Recognised source | Independent reader and the category information listed below |
| `close` | Open reader | Release that reader and its private state exactly once |
| `tag` | Reader and property index | UTF-8 name and value. Return END after the last property |
| `edit_tags` | Reader and named changes | New file with requested properties added, replaced or removed. A null value removes a key |
| `check` | Original source and optional report sink | Structural and integrity result with UTF-8 diagnostics, including when normal opening fails |
| `repair` | Original source, new destination and optional report sink | Separate repaired file. Describe changes and report failure if a complete repair is impossible |

The first three are required. Successful opening returns a non-null reader. Failed opening leaves the reader null and transfers no ownership. The other four are optional. Optional means that the function can be absent and its absence is detectable. A provider must never claim success for work it skipped.

## Images v1

**Entry** `infiltratr_image_provider_v1`

**Open returns** natural pixel dimensions, number of frames, bits per channel and whether transparency is present. A still has one frame. A scalable image may report zero for both natural dimensions.

| Function | Job and result |
|---|---|
| `render` | Required. Decode the main image into the supplied pixel surface at the requested dimensions |
| `thumbnail` | Produce a small preview, using an embedded preview where suitable |
| `render_region` | Read a rectangle in natural image coordinates and scale it to the destination |
| `render_frame` | Return a complete displayed animation frame by index and its duration in microseconds |
| `write` | Encode a supplied picture as a new file |
| `write_frames` | Encode a sequence of timed pictures supplied one frame at a time |

The top left is (0, 0). Apply stored orientation before measuring or selecting a region. Reject out-of-bounds rectangles. A region requires a defined natural size.

## Video v1

**Entry** `infiltratr_video_provider_v1`

**Open returns** picture dimensions, duration, frame count and nominal frame rate as a fraction. A rate of 0/0 means variable or unknown. Presentation timestamps determine actual timing.

| Function | Job and result |
|---|---|
| `read_frame` | Required. Decode the next picture in presentation order and return its start time and duration |
| `seek` | Move to the picture covering the requested time, or the first following picture in a gap |
| `thumbnail` | Return a representative still picture |
| `frame_at` | Return the picture at a time and its actual timing without moving the sequential reader |
| `chapter` | Return a chapter's start time and label by index |
| `clip` | Produce a new video for the requested time interval |
| `write` | Encode supplied timed pictures into a new video |

## Audio v1

**Entry** `infiltratr_audio_provider_v1`

**Open returns** sample rate in Hz, channel count, valid bits per sample and total sample frames. Each frame contains one sample per channel.

| Function | Job and result |
|---|---|
| `read_audio` | Required. Decode up to the requested frame capacity. Return the actual frame count and the first frame's time |
| `seek` | Move to the first sample frame at or after the requested time |
| `seek_frame` | Move to an exact sample frame by index |
| `cue` | Return a cue point's time and label by index |
| `artwork` | Render embedded cover artwork to the supplied surface |
| `peaks` | Return the minimum and maximum sample per channel for a specified range of frames |
| `clip` | Produce a new sound file for the requested time interval |
| `write` | Encode successive blocks of supplied samples into a new sound file |

Samples use interleaved signed 32-bit PCM in native byte order. Valid bits occupy the high bits. Lower unused bits are zero. Stereo order is left then right. Preserve source channel order for larger layouts. The supplied buffer holds at least capacity × channels samples. A successful nonempty read returns from one to capacity frames. Return END with zero frames at exhaustion.

## Archives v1

**Entry** `infiltratr_archive_provider_v1`

**Open returns** a reader. The same functions handle one unnamed item, many named members and directories, with or without compression.

| Function | Job and result |
|---|---|
| `list` | Required. Return a member's path, kind, media type when known, stored size and expanded size by index |
| `extract` | Required. Return the selected member's complete expanded bytes |
| `read_member` | Return an exact byte range of one expanded member |
| `test_member` | Check one member without saving its contents |
| `create` | Build an archive from the supplied files and directories |
| `add` | Produce a new archive with the supplied members added |
| `replace` | Replace a member's contents while retaining its name |
| `rename` | Change a member's relative path while retaining its contents |
| `remove` | Produce a new archive without the selected member |

The member index identifies the member even when names repeat. A single unnamed file may have a null path. A directory has a name and no content source. A zero-byte file has a valid, empty source. Indices are stable for the open reader. Extracting returns bytes and never writes to a path supplied by an archive. Reject changes the format cannot represent.

## Documents v1

**Entry** `infiltratr_document_provider_v1`

**Open returns** the page count for a stable layout. Pages may be different sizes.

| Function | Job and result |
|---|---|
| `page_size` | Required. Return the selected page's natural width and height at 96 pixels per inch |
| `render` | Required. Render the selected page into a supplied surface at the requested dimensions |
| `thumbnail` | Produce a preview of the document |
| `text` | Extract a page's UTF-8 text in reading order without a trailing NUL |
| `find` | Find the next exact UTF-8 match from a byte offset and return its byte offset in the same page text |
| `bookmark` | Return a bookmark's title and destination page by index |
| `compose` | Build a document from ordered page references. Supports splitting, joining, duplicating, reordering and rotating pages |
| `write_text` | Create a new document from UTF-8 text using the provider's default layout |

Page references belong to the same provider and remain open for the call. Rotations are zero to three clockwise quarter turns. Return END for an exhausted search. A format without accessible text can still provide page rendering.

## Call and data rules

- Each named C entry takes no arguments and returns an immutable table. Its identity fields are `struct_size`, `abi_version`, a stable `id`, a display `name` and space-separated extension hints without dots. The v1 table must extend through the final `repair` pointer, even when that pointer is null. Longer records are accepted. Version 1, nonempty identity and name, and a non-null extensions string are required. An empty string means no extension hints. IDs are unique within a category.
- All functions listed as required must exist. A null entry or invalid table is rejected independently of other exports. Other jobs are optional. A null pointer marks an unavailable function. Keep the table and its strings valid until unload. Keep the original source and reader valid until close. A returned property, label or path is borrowed until the next call on its reader.
- Calls are synchronous. A source supplies an exact byte length and offset reads. A destination starts empty and accepts exact writes at offsets. A write can revise an earlier range. The greatest written end offset defines the result length. A successful byte callback returns zero and transfers the entire range. Empty ranges at the end of a source are valid. Check bounds before arithmetic. Never overwrite the original. Discard an incomplete result on failure.
- All indices start at zero. Times are microseconds from the beginning of the supplied material. Clips include the start and exclude the end. A timed read returns END when exhausted. An exact clip must either respect the requested interval or report that it cannot. Writers request successive pictures or samples using the declared callbacks until END.
- Pixel buffers use the existing `InfiltratrSurface` from `infiltratr/graphics.h`. Surfaces have positive dimensions and enough storage for all pixels. Rows run top to bottom. Each 32-bit pixel is `0xAARRGGBB`. Fill the requested area without reallocating it. Preview functions preserve aspect ratio and clear unused pixels.
- `INFILTRATR_FILE_UNKNOWN` represents unavailable 64-bit counts, durations or member sizes. An exact input byte length is always required. If a progress callback is supplied, long operations periodically report completed and total units. Propagate cancellation and I/O failures. No exception crosses the C boundary.
- All value layouts and function signatures are fixed for v1. After publication, a job that needs a different contract receives a new version of its category. Other categories retain their current versions.

| Result | Meaning |
|---|---|
| 0 | Success |
| 1, 2 | No format match, end of sequence respectively |
| −1, −2, −3 | Invalid request, unsupported variant, damaged input |
| −4, −5, −6, −7 | I/O failure, limit reached, cancelled, out of memory |
| −8 | Job does not apply to this input |
