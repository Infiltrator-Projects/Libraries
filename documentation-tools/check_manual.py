#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the finished Infiltrator reference manuals. No network or provider code."""
from argparse import ArgumentParser
from collections import Counter
from hashlib import sha256
import re
from pathlib import Path
import sys

try:
    import pymupdf as fitz
except ImportError:
    import fitz  # PyMuPDF before the module rename

# Family, cover line, running head, accent and contents tint.
FAMILIES = {
    'Clock': ('TIMEKEEPING SYSTEMS', 'CLOCKS', 0x224EA1, 0xE9F0FE),
    'Calendar': ('CALENDAR SYSTEMS', 'CALENDARS', 0x006960, 0xE6F3F0),
    'Filesystem': ('STORAGE SYSTEMS', 'FILESYSTEMS', 0x60419A, 0xF0EBFB),
}


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def close(a, b, delta=.4):
    return len(a) == len(b) and all(abs(x-y) <= delta for x, y in zip(a, b))


def has_box(drawings, coords, colour):
    rgb = bytes.fromhex(f'{colour:06x}')
    return any(d['fill'] and close(d['rect'], coords) and
               close([x*255 for x in d['fill']], rgb, 1.1) for d in drawings)


def destinations(page, count):
    for link in page.get_links():
        if link['kind'] == fitz.LINK_URI:
            continue
        n = link.get('page')
        # Some PyMuPDF versions report Fit destinations as one-based strings.
        if isinstance(n, str) and n.isdecimal():
            n = int(n)-1
        require(isinstance(n, int) and 0 <= n < count, 'unresolved internal link')
        require(page.rect.contains(link['from']) and not link['from'].is_empty, 'invalid link rectangle')
        yield n+1, link['from']


def check_page(page, repo, version, family, resource, count, raster):
    cover, running, accent, tint = FAMILIES[family]
    number = page.number+1
    require(close(page.rect, (0, 0, 595.28, 841.89)), 'expected A4 portrait')
    rows = [s for b in page.get_text('dict', flags=0)['blocks'] for line in b.get('lines', [])
            for s in line['spans'] if s['text'].strip()]
    require(rows and all(s['bbox'][0] >= 43.5 and s['bbox'][2] <= 552 and
                         s['bbox'][1] >= 12 and s['bbox'][3] <= 830 for s in rows),
            'empty page or text outside the print margins')
    require(all('\ufffd' not in s['text'] for s in rows), 'missing character')
    foot = sorted((s for s in rows if 808 <= s['origin'][1] <= 815), key=lambda s: s['origin'][0])
    require(len(foot) >= 3 and foot[0]['text'] == repo and foot[-1]['text'] == f'{number:02}'
            and foot[-1]['font'] == 'LiberationSans-Bold' and abs(foot[-1]['size']-10) < .1,
            'incorrect footer or printed page number')
    def printed(value, font, size, y):
        return any(s['text'] == value and s['font'] == font and abs(s['size']-size) < .3
                   and abs(s['origin'][1]-y) <= 2 for s in rows)
    drawings = page.get_drawings()
    links = list(destinations(page, count))
    if number == 1:
        require(foot[-2]['text'] == 'Reading guide', 'missing reading guide')
        require(has_box(drawings, (0, 0, 595.28, 185), 0x102D42) and
                has_box(drawings, (44, 29, 71, 32), 0xFFC777), 'incorrect masthead')
        require(printed('INFILTRATOR   /   '+cover, 'LiberationSans-Bold', 9, 32)
                and printed('REFERENCE MANUAL', 'LiberationSans-Bold', 9, 32), 'incorrect series')
        require(any(s['font'] == 'LiberationSerif-Bold' and 32.9 <= s['size'] <= 35.1 and
                    abs(s['origin'][0]-44) < .2 and 60 < s['origin'][1] < 130 for s in rows),
                'incorrect title style')
        meta = f'InfiltratorOS     /     {version}     /     {resource.lower()}'
        require(printed(meta, 'LiberationSans', 10.3, 157), 'check VERSION and resource identifier')
        require(has_box(drawings, (44, 666, 551.28, 772), tint) and
                printed('IN THIS MANUAL', 'LiberationSans-Bold', 8.6, 684), 'missing contents panel')
        jumps = [p for p, box in links if 665 <= box.y0 <= 766]
        require(len(jumps) >= 8, 'contents panel links missing')
        for s in rows:
            if 671 < s['origin'][1] < 771 and s['text'].strip().isdigit():
                x, y = s['origin']
                require(any(p == int(s['text']) and box.contains(fitz.Point(x+2, y-3))
                            for p, box in links), 'printed destination disagrees with link')
    else:
        require(has_box(drawings, (0, 0, 595.28, 5), accent), 'incorrect family colour or top rule')
        require(printed('INFILTRATOR   /   '+running, 'LiberationSans-Bold', 8.7, 36),
                'incorrect running head')
        require(any(s['font'] == 'LiberationSans-Bold' and s['bbox'][2] > 550 and
                    32 < s['origin'][1] < 40 for s in rows), 'missing right running head')
    if raster:
        pixmap = page.get_pixmap(matrix=fitz.Matrix(1.25, 1.25), alpha=False)
        require(pixmap.width >= 744 and pixmap.height >= 1052, 'page did not render')
    return links


def check(root, raster, checksums):
    root = root.resolve()
    # Release worktrees and archive extractions can have arbitrary directory names.
    repo = root.name
    if (root/'Makefile').is_file():
        name = re.search(r'^PROVIDER_REPOSITORY\s*:=\s*([A-Za-z0-9-]+)\s*$',
                         (root/'Makefile').read_text(), re.M)
        if name:
            repo = name[1]
    identity = root/'standalone/identity.sh'
    if identity.is_file():
        name = re.search(r'^repository=(Filesystem-[A-Za-z0-9-]+)$', identity.read_text(), re.M)
        if name:
            repo = name[1]
    family, _, resource = repo.partition('-')
    require(family in FAMILIES and resource, 'use the provider repository directory')
    version = (root/'VERSION').read_text().strip()
    name = resource+'.pdf' if family == 'Filesystem' else 'GUIDE.pdf'
    path = root/'docs'/name
    if checksums:
        manifest = (root/'docs/RELEASE.sha256').read_text().splitlines()
        entries = [s for s in manifest if s.endswith('  docs/'+name)]
        require(entries == [sha256(path.read_bytes()).hexdigest()+'  docs/'+name],
                'missing, duplicate or stale manual checksum')
    with fitz.open(path) as doc:
        count = len(doc)
        toc = doc.get_toc()
        require(toc and toc[0] == [1, 'Reading guide', 1], 'incorrect first bookmark')
        require(all(1 <= row[2] <= count for row in toc), 'unresolved bookmark')
        require(doc.metadata['author'] == 'Infiltrator Projects', 'incorrect author')
        links = []
        for page in doc:
            try:
                links.append(check_page(page, repo, version, family, resource, count, raster))
            except ValueError as exc:
                raise ValueError(f'page {page.number+1}: {exc}') from exc
        if family == 'Filesystem':
            require([r[2] for r in toc] == list(range(1, count+1)), 'missing page bookmark')
            targets = {p for group in links[1:3] for p, _ in group}
            require(set(range(4, count+1)) <= targets, 'missing chapter or plate in contents')
            require(all({1, 2, count} <= {n for n, _ in group} for group in links[1:]),
                    'missing cover, contents or index shortcut')
            if resource == 'EXT':
                require('EXT-offline.zip' in doc.embfile_names(), 'missing offline archive')
            preview = root/'preview'/(repo+'.pdf')
            if resource == 'EXT2' or preview.exists():
                require(preview.read_bytes() == path.read_bytes(), 'preview differs from manual')
        else:
            sections = {title: p for level, title, p in toc if level == 1}
            require({'Rules and history', 'Arithmetic', 'Worked tables', 'Display and vocabulary',
                     'Interface', 'Offline rebuild', 'Verification', 'Sources', 'History and practice'}
                    <= sections.keys(), 'incomplete reference manual')
            require(set(sections.values())-{1} <= {p for p, _ in links[0]}, 'unlinked section')
        return count, sum(map(len, links))


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--render', action='store_true', help='also rasterise every page at 90 dpi')
    parser.add_argument('--checksums', action='store_true', help='verify each PDF against docs/RELEASE.sha256')
    parser.add_argument('repositories', type=Path, nargs='+')
    args = parser.parse_args()
    totals = Counter()
    for root in args.repositories:
        try:
            pages, links = check(root, args.render, args.checksums)
            totals.update(books=1, pages=pages, links=links)
            print(f'PASS {root.resolve().name}  {pages} pages  {links} internal links')
        except (ValueError, RuntimeError, OSError) as exc:
            print(f'FAIL {root.resolve().name}  {exc}', file=sys.stderr)
            totals.update(failed=1)
    print('{books} passed, {failed} failed, {pages} pages, {links} internal links'.format_map(totals))
    return int(bool(totals['failed']))


if __name__ == '__main__':
    sys.exit(main())
