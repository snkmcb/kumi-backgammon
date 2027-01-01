"""Generate the Windows icon and the GitHub social preview with resvg-py 0.6.0."""
from pathlib import Path
from struct import pack

import resvg_py

assets = Path(__file__).resolve().parent
resources = assets.parents[1] / "src/platform/resources"


def render_icon():
    sizes = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)
    entries = bytearray(pack("<HHH", 0, 1, len(sizes)))
    payload = bytearray()
    for size in sizes:
        master = "backgammon-small.svg" if size <= 32 else "backgammon.svg"
        png = resvg_py.svg_to_bytes(svg_path=str(resources / master), width=size, height=size)
        offset = 6 + len(sizes) * 16 + len(payload)
        # ICO represents a 256-pixel edge by zero.
        edge = size % 256
        entries.extend(pack("<BBBBHHII", edge, edge, 0, 0, 1, 32, len(png), offset))
        payload.extend(png)
    (resources / "backgammon.ico").write_bytes(entries + payload)


def render_preview():
    source = resources / "backgammon.svg"
    if not source.is_file():
        raise FileNotFoundError(source)
    preview = resvg_py.svg_to_bytes(svg_path=str(assets / "social-preview.svg"), resources_dir=str(assets))
    (assets / "social-preview.png").write_bytes(preview)


if __name__ == "__main__":
    render_icon()
    render_preview()
