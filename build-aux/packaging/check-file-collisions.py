#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check a staged package against a clean target installation."""

import argparse
import os
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stage', type=Path, help='DESTDIR package root')
    parser.add_argument('--against', type=Path, required=True,
                        help='target filesystem root with GNOME Settings installed')
    args = parser.parse_args()
    stage = args.stage.resolve()
    target = args.against.resolve()
    if not stage.is_dir() or not target.is_dir() or stage == target:
        parser.error('stage and target must be separate existing directories')

    count = 0
    collisions = []
    for directory, subdirs, files in os.walk(stage):
        for name in sorted(subdirs + files):
            path = Path(directory) / name
            relative = path.relative_to(stage)
            if path.is_symlink():
                if name in subdirs:
                    subdirs.remove(name)
            elif path.is_dir():
                # Shared directories are safe only if the type is compatible.
                existing = target / relative
                if existing.is_symlink() or (existing.exists() and not existing.is_dir()):
                    collisions.append(relative)
                continue

            count += 1
            if os.path.lexists(target / relative):
                collisions.append(relative)

    if not count:
        parser.error('stage contains no package files')
    for path in sorted(collisions):
        print(f'Collision at /{path}')
    print(f'Checked {count} staged files and symlinks. Found {len(collisions)} collisions.')
    return int(bool(collisions))


if __name__ == '__main__':
    raise SystemExit(main())
