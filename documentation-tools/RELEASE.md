# Calendar and clock packaging

Run `python3 common/tools/prepare-temporal-release.py` from a provider checkout when editing manuals, Makefile metadata or test vectors. The maintainer regenerates the PDF with Ghostscript, then commits the PDF, test inputs and checksum list with the source. The native installer and portable build do not run that renderer. The `--keep-manual` option is for fixture changes when the reviewed document is unchanged.

Each test record stores its original fields separated by NUL, base64 encoded on one line. Empty strings and line breaks survive without evaluating any test data as shell. The test runner verifies the source, derived data and number of cases before accepting the result.
