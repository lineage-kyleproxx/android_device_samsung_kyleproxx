#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Move the stock BCM OMX component directory scan with the vendor blobs."""
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = path.read_bytes()
old = b'/system/lib\0'
new = b'/vendor/lib\0'
if data.count(old) == 1 and new not in data:
    path.write_bytes(data.replace(old, new))
elif old in data or data.count(new) != 1:
    sys.exit('Unexpected Broadcom OMX component path in ' + str(path))
