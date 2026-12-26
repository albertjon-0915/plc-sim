"""Make the app icon and installer pictures in build/ (run by build.bat).

Both pictures are in client/assets; replace them and run build.bat to change them:
  itronics-icon.png      the iT symbol on the PLC chip, for icons. Square, 256x256 or larger.
  itronics-official.png  the full logo, for the last page of the installer.
Other shapes are centred, not cropped or stretched.
"""

from pathlib import Path

from PIL import Image, ImageChops, ImageOps

ICON_SIZES = [16, 24, 32, 48, 64, 128, 256]

client_dir = Path(__file__).resolve().parent.parent
build_dir = client_dir.parent / "build"
build_dir.mkdir(exist_ok=True)
icon = Image.open(client_dir / "assets" / "itronics-icon.png").convert("RGBA")
logo = Image.open(client_dir / "assets" / "itronics-official.png").convert("RGB")


def fit(size):
    """The icon centred on a transparent square."""
    return ImageOps.pad(icon, (size, size), Image.Resampling.LANCZOS, color=(0, 0, 0, 0))


def save_picture(name, width, height, image):
    """Save an image centred on white, as Inno Setup needs."""
    picture = Image.new("RGB", (width, height), "white")
    mask = image if image.mode == "RGBA" else None
    picture.paste(image, ((width - image.width) // 2, (height - image.height) // 2), mask)
    picture.save(build_dir / name)


def trimmed(image):
    """The image without its white margin."""
    white = Image.new("RGB", image.size, "white")
    return image.crop(ImageChops.difference(image, white).getbbox())


fit(256).save(build_dir / "icon.ico", sizes=[(size, size) for size in ICON_SIZES])
save_picture("wizard-large.bmp", 328, 628, ImageOps.contain(trimmed(logo), (264, 400), Image.Resampling.LANCZOS))
save_picture("wizard-small.bmp", 138, 138, fit(138))
