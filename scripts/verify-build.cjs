"""Quick verification — checks if all build resources exist."""

import os
import sys

errors = []
warnings = []

print("Checking build resources...\n")

# 1. Check main.py syntax
try:
    with open('app/main.py', 'r') as f:
        compile(f.read(), 'main.py', 'exec')
    print("✓ app/main.py — syntax OK")
except SyntaxError as e:
    errors.append(f"✗ app/main.py — syntax error: {e}")

# 2. Check index.html exists
html_path = 'index.html'
if os.path.exists(html_path):
    size = os.path.getsize(html_path)
    print(f"✓ index.html — {size:,} bytes ({size/1024:.1f} KB)")
else:
    errors.append(f"✗ {html_path} not found")

# 3. Check assets folder
assets_dir = 'client/_files/assets'
if os.path.isdir(assets_dir):
    files = [f for f in os.listdir(assets_dir) if not f.startswith('.')]
    total_size = sum(os.path.getsize(os.path.join(assets_dir, f)) 
                     for f in files if os.path.isfile(os.path.join(assets_dir, f)))
    subdirs = [d for d in os.listdir(assets_dir) if os.path.isdir(os.path.join(assets_dir, d))]
    print(f"✓ client/_files/assets/ — {len(subdirs)} folders, {total_size:,} bytes")
    for sd in subdirs:
        count = len([f for f in os.listdir(os.path.join(assets_dir, sd))])
        print(f"  └─ {sd}/ ({count} files)")
else:
    errors.append(f"✗ {assets_dir} not found")

# 4. Check PyInstaller spec
spec_path = 'app/build.spec'
if os.path.exists(spec_path):
    print("✓ app/build.spec — exists")
else:
    errors.append(f"✗ {spec_path} not found")

# 5. Check requirements.txt
req_path = 'app/requirements.txt'
if os.path.exists(req_path):
    with open(req_path) as f:
        lines = [l.strip() for l in f.readlines() if l.strip()]
    print(f"✓ app/requirements.txt — {len(lines)} package(s)")
else:
    errors.append(f"✗ {req_path} not found")

# 6. Verify pywebview and pyinstaller are importable
try:
    import pywebview
    print(f"✓ pywebview v{pywebview.__version__} installed")
except ImportError:
    errors.append("✗ pywebview not importable")

try:
    import PyInstaller
    print(f"✓ PyInstaller available")
except ImportError:
    errors.append("✗ PyInstaller not importable")

# Summary
print("\n" + "="*40)
if errors:
    print(f"FOUND {len(errors)} ERROR(S):\n")
    for e in errors:
        print(f"  {e}")
    print(f"\nPlease fix these before building.")
elif warnings:
    print(f"All checks passed! {len(warnings)} warning(s)\n")
    for w in warnings:
        print(f"  ⚠ {w}")
else:
    print("ALL CHECKS PASSED ✓")
    print("\nTo build the .exe, run:")
    print("  pyinstaller app\\build.spec")
    print("\nOr double-click: build.bat")
