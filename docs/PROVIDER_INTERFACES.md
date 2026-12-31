<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# Provider interfaces and DataTypes

A provider interface describes the questions a program can ask a module and the data it can expect back. The ABI is the binary form of that agreement. A template is a small, buildable example for a provider author. A production provider lives in its own repository and implements a real specification.

For example, an image viewer can ask for pixels within a particular width and height. The installed image provider recognises the bytes and decodes them. The viewer needs no list of formats, file extensions or decoder names. An application that wants to save an image can ask which providers offer an encoder.

## What lives where

| Owner | Responsibility |
|---|---|
| Common in this repository | Versioned declarations, checks and synthetic examples |
| An independent provider repository | Format recognition, implementation, tests, documentation, packaging and updates |
| The system or application loading modules | Trusted installation locations, discovery, lifetime, input, output limits and user decisions |
| The application | Presentation, requested operation, progress, cancellation, conflict resolution and publication of successful work |

The ten family templates use three existing contracts and seven new operation groups. No installed resource needs to be rebuilt to use the existing interfaces. The new DataTypes v1 contract is available in source for integration. This change does not install codecs or switch existing applications to the new interfaces.

| Generator family | Contract | Example operation |
|---|---|---|
| [filesystem](../provider-templates/filesystem.cpp) | [Common filesystem v2](../include/infiltratr/filesystem_module_v2.h) | Probe a read-only memory image |
| [calendar](../provider-templates/calendar.cpp) | [Calendar v1](../include/infiltratr/temporal_calendar.h) | Convert a Julian day number, format it and navigate a period |
| [clock](../provider-templates/clock.cpp) | [Clock v1](../include/infiltratr/temporal_clock_resource.h) | Format an instant and compute the next visible tick |
| [image](../provider-templates/image.cpp) | `IdtImageV1` | Decode and encode pixels |
| [video](../provider-templates/video.cpp) | `IdtVideoV1` | Return a frame at a requested time |
| [audio](../provider-templates/audio.cpp) | `IdtAudioV1` | Decode a range of PCM samples |
| [container](../provider-templates/container.cpp) | `IdtContainerV1` | Enumerate tracks and deliver timestamped packets |
| [archive](../provider-templates/archive.cpp) | `IdtArchiveV1` | List members, extract one or create an archive |
| [compression](../provider-templates/compression.cpp) | `IdtCompressionV1` | Compress or expand a byte stream |
| [document](../provider-templates/document.cpp) | `IdtDocumentV1` | Count pages, render a page and extract text |

## Generate one independent project

Run the [generator](../tools/new-provider.sh) from the root of a reviewed checkout. Choose a lowercase identifier and a new output directory with an existing parent. This example places the result next to the checkout.

```sh
bash tools/new-provider.sh image prism ../Image-Prism
make -C ../Image-Prism check
```

The resulting project builds offline. It contains only the selected provider, its test code, required Common headers, header checksums, build rules, licence and instructions. The generator does not create a GitHub repository or alter a pre-existing destination. Every example uses a `sample-` identity. Its test data is deliberately synthetic. Replace that identity, implementation and fixtures before any real use. Keep the ABI headers pinned and review any changes to their checksums.

Linux builds use a C++20 compiler and linker, Make, the shell and standard build utilities. The module links without the C or C++ runtime. The test harness uses the system loader. The audit checks for imported symbols, dynamic library dependencies, startup hooks and unexpected exports.

## The seven DataTypes groups

The [public C ABI](../include/infiltratr/datatype_v1.h) is shared by the seven groups. A C++20 provider exposes one C symbol, `infiltratr_datatype_provider_v1`. Its result is an immutable table valid until the module is unloaded. A single provider can offer more than one group. A group number identifies a capability family, never a specific format.

1. The proposed native directory is `/System/Resources/DataTypes`. Establish trust and execution policy before loading native code. Restrict discovery to approved modules and ignore hidden files and symbolic links. The [hosted adapter](../include/infiltratr/datatype_loader_v1.h) inspects an already-open library. A freestanding host can resolve the same symbol with its own loader.
2. Validate the table through [the portable contract helpers](../include/infiltratr/datatype_contract_v1.h). The ID has up to 63 lowercase ASCII letters, digits and single separating hyphens. Names, media types and space-separated extension hints are borrowed, NUL-terminated strings of up to 255 bytes. Interpret user-facing text as UTF-8. Never use the display name for identity.
3. Call `idt_group_v1` for a family. A null callback means that operation is unavailable. To enumerate writers, inspect the encode, create, mux or compress callbacks. A writer can exist without a reader.
4. For reading, call `idt_select_v1` with the desired family, a predicate for the required operation, up to 65,536 prefix bytes and the full stream length. Probing is read-only. A result from 1 to 100 expresses confidence. Zero declines. Invalid tables, errors and scores outside that range cannot win. A tie for the highest score returns `IDT_AMBIGUOUS` and leaves no selection. A caller can then request an explicit choice. A missing match leaves the original file accessible.
5. Invoke the selected operation. Keep the loaded module and input stable until the call and all callbacks return. Validate outputs before use. Discard partial results after a failure. Refresh catalogues between requests, retaining old modules while any borrowed pointer remains in use.

Adding a format to a family requires no change to its consumers. An operation with genuinely new semantics needs an agreed extension and a consumer that understands it. Existing operation and record prefixes keep their meanings. Providers answer unsupported versions with a null pointer. Use a new major version for incompatible changes. Keep filesystem v2 and the two temporal v1 interfaces on their own entry points and discovery paths.

## Data exchange

- Sources provide exact, range-checked reads. Sinks accept complete chunks and account for remaining bytes. The host enforces an independent output budget, including across nested operations. Use staging for anything that must be recoverable.
- All records start with their size and version, or a group header containing those values. Use the full v1 size. Reject truncated or incompatible records. All calls are synchronous. Callback data can be used only during the callback. Copy what must outlive it.
- `IdtJobV1` may be null. Where available, honour cancellation, report progress and pair host allocations with host releases in the same job. C++ exceptions must stay inside the module. Release all job state before returning.
- `IDT_OK` denotes success and `IDT_DONE` denotes the end of a sequence. Negative statuses identify invalid requests, unsupported operations, damaged input, resource limits, I/O, cancellation, allocation, ambiguity or missing matches. Propagate callback failures. Applications decide how to present them.
- Positions, entry indices, track numbers and page numbers start at zero. Time values use microseconds. Video frames carry timestamps and duration. Pictures contain top-down RGBA8 rows with straight alpha. Validate dimensions, byte counts and row stride against the requested bounds. Sound uses signed native-order interleaved 32-bit PCM.
- The container owns track and packet framing. A codec owns its elementary stream. A compression module expands or packs bytes. An archive module owns its member table. An archive member path is a suggestion. The host validates paths and controls extraction destinations, conflicts and publication.

For a compressed archive, expand the input, identify the expanded bytes again, list the members and pass the requested member to an appropriate preview provider. The application can impose a depth limit and aggregate byte limit without hardcoding the formats present at each step.

## Demonstration and verification

```sh
make provider-templates-check
```

The [test](../tests/provider_templates.sh) starts a [C11 host](../tests/provider_host.c) before it chooses the synthetic format identifier or creates a provider. The host sees an unknown file. The test then installs a new module in a private directory, rescans and checks the exact four decoded pixel bytes. It also checks an ambiguous match, unrelated and missing modules, wrong versions, malformed tables, removal and a compression → archive → image chain. One host process stays alive throughout. The test never writes to system resource directories or a disk device.

The other three templates also pass through the existing Common loaders. The filesystem sample offers only a probe against a private memory buffer. The calendar and clock samples use artificial cycles for testing. These tests verify interoperability and ownership boundaries. Individual formats still require their own independent qualification.
