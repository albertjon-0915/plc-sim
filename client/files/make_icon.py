"""Make the app icon and installer pictures in build/ (run by build.bat).

To change the logo, replace client/assets/itronics-icon.png and run build.bat.
A square PNG of 256x256 or larger looks best; other shapes are centred, not
cropped or stretched.
"""

from pathlib import Path

from PIL import Image, ImageOps

ICON_SIZES = [16, 24, 32, 48, 64, 128, 256]

client_dir = Path(__file__).resolve().parent.parent
build_dir = client_dir.parent / "build"
build_dir.mkdir(exist_ok=True)
logo = Image.open(client_dir / "assets" / "itronics-icon.png").convert("RGBA")


def fit(size):
    """The logo centred on a transparent square."""
    return ImageOps.pad(logo, (size, size), Image.Resampling.LANCZOS, color=(0, 0, 0, 0))


def save_picture(name, width, height, logo_size, background):
    """Save the logo centred on a plain background, as Inno Setup needs."""
    picture = Image.new("RGB", (width, height), background)
    icon = fit(logo_size)
    picture.paste(icon, ((width - logo_size) // 2, (height - logo_size) // 2), icon)
    picture.save(build_dir / name)


fit(256).save(build_dir / "icon.ico", sizes=[(size, size) for size in ICON_SIZES])
save_picture("wizard-large.bmp", 328, 628, 240, "#E6F1FA")
save_picture("wizard-small.bmp", 138, 138, 126, "#FFFFFF")
