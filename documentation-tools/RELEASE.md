# Infiltrator reference manual standard

Each installed resource has one PDF. The first page is a working example with a linked reading guide. A reader can recognise the family by its accent, find the installed version under the title and match a printed page to its repository using the footer.

| Resource | Cover category | Running head | Accent | Contents panel | Example |
| --- | --- | --- | --- | --- | --- |
| Clock | Timekeeping systems | Clocks | `#224EA1` | `#E9F0FE` | [Standard 24-hour clock](https://github.com/Infiltrator-Projects/Clock-Standard-24/blob/main/docs/GUIDE.pdf) |
| Calendar | Calendar systems | Calendars | `#006960` | `#E6F3F0` | [Gregorian calendar](https://github.com/Infiltrator-Projects/Calendar-Gregorian/blob/main/docs/GUIDE.pdf) |
| Filesystem | Storage systems | Filesystems | `#60419A` | `#F0EBFB` | [Linux EXT](https://github.com/Infiltrator-Projects/Filesystem-EXT/blob/main/docs/EXT.pdf) and [Linux EXT2](https://github.com/Infiltrator-Projects/Filesystem-EXT2/blob/main/docs/EXT2.pdf) |

## Page specification

Positions are in PDF points, measured from the top left. A point is 1/72 inch. Use portrait A4, 595.28 by 841.89 points. The left and right margins are 44 points. Keep text selectable and embed the Liberation families. Retain script-specific fonts wherever the language requires them.

| Element | Placement and typography |
| --- | --- |
| Masthead | Full-width navy `#102D42` through y 185. Gold `#FFC777` bar at x 44, y 29, 27 by 3 points. Set the white series name at x 80 and gold “REFERENCE MANUAL” flush right, 9 pt Liberation Sans Bold. |
| Title | White Liberation Serif Bold, 35 pt, baseline y 84. A long title can break over two lines at 33 pt. |
| Identification | InfiltratorOS, VERSION and lower-case resource ID separated by slashes. Set in 10.3 pt Liberation Sans on a baseline at y 157. |
| Reading guide | One or two introductory lines at 13 pt. Use a real calculation, comparison or annotated map, then explain how to read it. |
| Navigation | Tinted panel from y 666 to 772. Place “IN THIS MANUAL” above two columns of linked page numbers and names. Use physical PDF page numbers, counting the cover as 01. |
| Running head | A 5 pt family stripe. Put the family name at left, the resource or history section at right and the header baseline near y 36. |
| Chapter | 8.8 pt bold family-coloured label, a navy 23.8 pt Liberation Serif Bold title, then 10.9 pt Liberation Sans with 14.66 pt leading. Use 15.5 pt serif subheadings and Liberation Mono for literal code. |
| Tables | White labels on navy, pale alternating rows, explicit units. Label diagrams directly or provide a keyed table. |
| Footer | Fine rule near y 794, repository name at left, section and zero-padded page at right. Use 8.5 to 9 pt captions and a 10 pt bold page number. |

Historical essays have their own reading rhythm with larger body text, a history heading and a footer rule at y 790. This variant retains the margins, type families, stripe, running heads and continuous numbering. The contents of the navigation panel follow the subject. A filesystem can include separate contents pages, plates and an index. A clock or calendar can include astronomy and historical articles.

## Check an edition

Run [check_manual.py](check_manual.py) with Python 3 and PyMuPDF on the documentation workstation. It accepts individual repository directories. The following example assumes sibling checkouts.

```sh
python3 Libraries/documentation-tools/check_manual.py --render --checksums \
    Clock-* Calendar-* Filesystem-EXT Filesystem-EXT2
```

The check reads the files without changing them. It checks the cover, margins, type, family colours, version, resource identity, physical page numbers, bookmarks and internal link targets. It also checks the EXT attachment and the EXT2 preview. The render option rasterises each page at 90 dpi. The checksum option checks the manual entry in each release manifest. Omit it for an editorial proof before updating the manifest. Inspect the worked examples and the densest tables visually. Link checks cover internal destinations only.

### Clocks and calendars

The reviewed master is `docs/GUIDE.pdf`. The short metadata in `docs/GUIDE.json` cannot reconstruct the technical chapters, examples or historical material. Keep `docs/HISTORY.md`, article bookmarks and README page links in step with the master. The documentation export script in this directory validates and copies a long edition when the history file is present. An older pinned copy of the script may still produce a short summary. Run the checker from this checkout independently of the provider's pinned interface.

After replacing the reviewed master, run `bash tools/refresh-inputs.sh` in a clock repository or `bash tools/refresh.sh` in a calendar repository. Verify both manifests from the provider root.

```sh
sha256sum --strict --quiet -c docs/PROVIDER.sha256
sha256sum --strict --quiet -c docs/RELEASE.sha256
```

Legacy checkouts without the history edition use the earlier summary renderer. Their fixture preparation stores fields separated by NUL and encodes one record per line in base64. This preserves empty strings and line breaks without evaluating test data as shell.

### Filesystems

The two filesystem handbooks use identical copies of `tools/reference_style.py` so the maintainers can work offline. Keep the copies in sync. Each `tools/render_reference.py` supplies the subject matter and illustrations. Generate the PDF from its own repository, update that repository's manifests and run its handbook tests. The provider build and installer use the finished PDF directly. They require no fonts, Python packages or PDF utilities for typesetting.
