import os, struct, sys

path = os.path.join(os.environ["RUNNER_TEMP"], "QtSdk-offline-win-x86-v1.2.1.exe")
report = os.path.join(os.environ["GITHUB_WORKSPACE"], "qt-sdk-payload-manifest.txt")
size = os.path.getsize(path)
cookie = struct.pack("<Q", 0xC2630A1C99D668F8)

def read_exact(f, n):
    b = f.read(n)
    if len(b) != n:
        raise ValueError(f"Unexpected EOF reading {n} bytes at {f.tell()}")
    return b

def read_i64(f):
    return struct.unpack("<q", read_exact(f, 8))[0]

def read_byte_array(f):
    n = read_i64(f)
    if n < 0 or n > 1024 * 1024:
        raise ValueError(f"Invalid QByteArray length: {n}")
    return read_exact(f, n)

with open(path, "rb") as f:
    tail_size = min(size, 1024 * 1024)
    f.seek(size - tail_size)
    tail = f.read(tail_size)
    rel = tail.rfind(cookie)
    if rel < 0:
        raise SystemExit("Qt Installer Framework magic cookie was not found in the final 1 MiB.")
    cookie_pos = size - tail_size + rel
    f.seek(cookie_pos - 40)
    operations_start, operations_end, resource_count, data_block_size, marker = struct.unpack("<5q", read_exact(f, 40))
    end_of_data = cookie_pos + 8
    if marker != 0x12023233:
        raise SystemExit(f"Unexpected installer marker: 0x{marker & ((1<<64)-1):016X}")
    if resource_count < 0 or resource_count > 100000 or data_block_size <= 0 or data_block_size > end_of_data:
        raise SystemExit("Installer binary layout contains invalid sizes.")
    data_block_start = end_of_data - data_block_size

    # The component-index pointer sits immediately before the resource offset table.
    index_pointer_pos = end_of_data - 48 - (16 * resource_count) - 16
    f.seek(index_pointer_pos)
    index_relative = read_i64(f)
    index_pos = data_block_start + index_relative
    if index_pos < data_block_start or index_pos >= cookie_pos:
        raise SystemExit(f"Component index pointer is out of bounds: {index_pos}")

    f.seek(index_pos)
    component_count = read_i64(f)
    if component_count < 0 or component_count > 10000:
        raise SystemExit(f"Invalid component count: {component_count}")

    rows = []
    for ci in range(component_count):
        component_name = read_byte_array(f).decode("utf-8", "replace")
        component_offset = read_i64(f)
        component_length = read_i64(f)
        component_data_pos = data_block_start + component_offset
        if component_data_pos < data_block_start or component_length < 8 or component_data_pos + component_length > end_of_data:
            raise SystemExit(f"Invalid component data range for {component_name}")
        save_pos = f.tell()
        f.seek(component_data_pos)
        archive_count = read_i64(f)
        if archive_count < 0 or archive_count > 10000:
            raise SystemExit(f"Invalid archive count for {component_name}: {archive_count}")
        for ai in range(archive_count):
            archive_name = read_byte_array(f).decode("utf-8", "replace")
            archive_offset = read_i64(f)
            archive_length = read_i64(f)
            absolute_offset = data_block_start + archive_offset
            if archive_length < 0 or absolute_offset < data_block_start or absolute_offset + archive_length > end_of_data:
                raise SystemExit(f"Invalid archive range: {component_name}/{archive_name}")
            rows.append((component_name, archive_name, absolute_offset, archive_length))
        f.seek(save_pos)
    trailing_count = read_i64(f)
    if trailing_count != component_count:
        raise SystemExit(f"Component index footer mismatch: {trailing_count} != {component_count}")

with open(report, "w", encoding="utf-8") as out:
    out.write(f"Installer size: {size:,} bytes\n")
    out.write(f"Magic cookie offset: {cookie_pos:,}\n")
    out.write(f"Installer marker: 0x{marker:016X}\n")
    out.write(f"Component count: {component_count}\n")
    out.write(f"Archive count: {len(rows)}\n")
    for component, archive, offset, length in rows:
        out.write(f"{component}\t{archive}\t{offset}\t{length}\n")

# Extract only Symbian-related package archives by their verified Qt IFW index ranges.
selected = [(c, a, o, n) for c, a, o, n in rows
            if c.startswith("com.nokia.ndk.tools.symbian")
            or c == "com.nokia.ndk.api.qtcomponents.symbian.anna"
            or c == "com.nokia.ndk.api.qtcomponents.sis"]
outdir = os.path.join(os.environ["GITHUB_WORKSPACE"], "qt-sdk-archive-inspection")
os.makedirs(outdir, exist_ok=True)
import subprocess, shutil
sevenzip = shutil.which("7z") or shutil.which("7za")
if not sevenzip:
    raise SystemExit("7-Zip executable is not available on this runner.")
with open(path, "rb") as source, open(report, "a", encoding="utf-8") as out:
    out.write("\nSelected Symbian archive listing:\n")
    for idx, (component, archive, offset, length) in enumerate(selected):
        safe = "".join(ch if ch.isalnum() or ch in "._-" else "_" for ch in archive)
        target = os.path.join(outdir, f"{idx:02d}_{safe}")
        source.seek(offset)
        data = source.read(length)
        if len(data) != length:
            raise SystemExit(f"Short read for {archive}: {len(data)} of {length}")
        with open(target, "wb") as dest:
            dest.write(data)
        result = subprocess.run([sevenzip, "l", "-slt", target],
                                text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        out.write(f"\n### {component} / {archive} ({length} bytes), 7z exit={result.returncode}\n")
        out.write(result.stdout[-12000:])
        print(f"{component} | {archive} | bytes={length:,} | 7z-list-exit={result.returncode}")
        if result.returncode != 0:
            raise SystemExit(f"7-Zip could not list indexed archive {archive}")
print(f"Installer size: {size:,} bytes")
print(f"Qt IFW cookie offset: {cookie_pos:,}")
print(f"Component count: {component_count}; embedded archives: {len(rows)}")
print(f"Selected Symbian archives inspected: {len(selected)}")
print(f"Manifest and listings: {report}")
