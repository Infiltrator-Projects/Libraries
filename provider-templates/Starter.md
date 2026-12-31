<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
# @ID@

This is a synthetic @FAMILY@ provider for learning and testing. Keep it in a scratch directory.
It uses a reserved sample identity. It has no installer and is unsuitable for production use.

Run `make check` in this directory on Linux with a C++20 toolchain, GNU Make, binutils and coreutils.
The result is `build/@ID@.so`. The verification executable uses the platform loader.
The provider has no linked runtime libraries, unresolved imports or startup hooks.
The bundled headers are an exact snapshot. Verify them with `sha256sum -c CONTRACT.sha256`.

## Turning the starter into a real provider

1. Read the bundled interface and the example in `provider.cpp`. Review every callback and failure path.
2. Replace the synthetic data, identity, recognition logic and tests with the actual specification.
   DataTypes starters share example code in `datatype.hpp`. The signature in that file is only for testing.
3. Give the module a stable identity, display name and output name. Advertise only implemented operations.
   Keep sample IDs separate from real IDs. Preserve the ABI and header snapshot.
4. Add independent reference fixtures and negative tests for the supported functionality.
   Verify the actual host can load and use the result. Document all limits.
5. Manage packaging, documentation, release version and qualification in the owning repository.

The independent generator never registers, releases or installs this example.
