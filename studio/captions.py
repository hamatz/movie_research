"""Leave a selectable Japanese mov_text track off when opened in QuickTime."""

import struct
from pathlib import Path


def boxes(data, start: int, end: int):
    while start + 8 <= end:
        size, name = struct.unpack_from(">I4s", data, start)
        header = 8
        if size == 1:
            size = struct.unpack_from(">Q", data, start + 8)[0]
            header = 16
        elif size == 0:
            size = end - start
        if not header <= size <= end - start:
            raise ValueError("Invalid MP4 box")
        yield name, start + header, start + size
        start += size


def deselect_subtitles(file: Path):
    # FFmpeg enables a lone subtitle when muxing MOV/MP4. Work on a freshly
    # encoded temporary file only. Leave the video and audio payload untouched.
    data = file.read_bytes()
    (movie,) = [(a, b) for name, a, b in boxes(data, 0, len(data)) if name == b"moov"]
    flags = []
    for name, start, end in boxes(data, *movie):
        if name != b"trak":
            continue
        fields = {n: (a, b) for n, a, b in boxes(data, start, end)}
        media = {n: (a, b) for n, a, b in boxes(data, *fields[b"mdia"])}
        handler = media[b"hdlr"][0]
        if data[handler + 8 : handler + 12] not in (b"sbtl", b"subt", b"text"):
            continue
        header = fields[b"tkhd"][0]
        if data[header] not in (0, 1) or b"tx3g" not in data[start:end]:
            raise ValueError("Unexpected subtitle type")
        flags.append(header + 3)
    (offset,) = flags
    with file.open("r+b") as stream:
        stream.seek(offset)
        stream.write(bytes([data[offset] & 0xFE]))
