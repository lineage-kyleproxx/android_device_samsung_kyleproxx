#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Redirect the Hawaii GLES driver to our ICU 4.8 adapter on Android Q."""
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = path.read_bytes()
# Keep the ELF string table and every other offset intact.
old = b'\0libicuuc.so\0'
new = b'\0libicu48.so\0'
if data.count(old) == 1 and new not in data:
    path.write_bytes(data.replace(old, new))
elif old in data or data.count(new) != 1:
    sys.exit('Unexpected ICU dependency in ' + str(path))
