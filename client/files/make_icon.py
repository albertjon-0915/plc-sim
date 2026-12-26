"""Convert client/files/icon.png to build/icon.ico (run by build.bat).

To change the app icon, replace icon.png and run build.bat. A square PNG of
256x256 or larger looks best; other shapes are centred, not cropped or stretched.
"""

from pathlib import Path

from PIL import Image, ImageOps

SIZES = [16, 24, 32, 48, 64, 128, 256]

files_dir = Path(__file__).resolve().parent
output = files_dir.parent.parent / "build" / "icon.ico"

image = Image.open(files_dir / "icon.png").convert("RGBA")
square = ImageOps.pad(image, (256, 256), Image.Resampling.LANCZOS, color=(0, 0, 0, 0))
output.parent.mkdir(exist_ok=True)
square.save(output, sizes=[(size, size) for size in SIZES])
