#!/usr/bin/env python3
"""Nén app HTML thành webapp.h để ESP32 phát qua WiFi.
Chạy lại mỗi khi sửa app:  python3 tools/build_webapp.py
"""
import gzip, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "app", "MayBanBong_App.html")
DST = os.path.join(ROOT, "firmware", "MayBanBong_ESP32", "webapp.h")

src = sys.argv[1] if len(sys.argv) > 1 else SRC
dst = sys.argv[2] if len(sys.argv) > 2 else DST
raw = open(src, "rb").read()
gz = gzip.compress(raw, compresslevel=9, mtime=0)
lines = []
for i in range(0, len(gz), 20):
    lines.append("  " + ",".join("0x%02x" % b for b in gz[i:i + 20]) + ",")
with open(dst, "w", encoding="utf-8") as f:
    f.write("// TỰ ĐỘNG TẠO bởi tools/build_webapp.py từ app/MayBanBong_App.html — đừng sửa tay\n")
    f.write("#pragma once\n#include <pgmspace.h>\n")
    f.write("const size_t WEBAPP_GZ_LEN = %d;  // gốc %d byte\n" % (len(gz), len(raw)))
    f.write("const uint8_t WEBAPP_GZ[] PROGMEM = {\n" + "\n".join(lines) + "\n};\n")
print("webapp.h: %d -> %d byte (gzip)" % (len(raw), len(gz)))
