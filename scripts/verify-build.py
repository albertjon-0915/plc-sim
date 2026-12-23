"""Quick verification — checks if all build resources exist."""

import os
import sys

errors = []
warnings = []

print("Checking build resources...\n")

# 1. Check main.py syntax
try:
    with open('app/main.py', 'r', encoding='utf-8') as f:
        compile(f.read(), 'main.py', 'exec')
    print("[OK] app/main.py — syntax OK")
except SyntaxError as e:
    errors.append(f"[FAIL] app/main.py — syntax error: {e}")

# 2. Check index.html exists
html_path = 'index.html'
if os.path.exists(html_path):
    size = os.path.getsize(html_path)
    print(f"[OK] index.html — {size:,} bytes ({size/1024:.1f} KB)")
else:
    errors.append(f"[FAIL] {html_path} not found")

# 3. Check assets folder
assets_dir = os.path.join('client', '_files', 'assets')
if os.path.isdir(assets_dir):
    files = [f for f in os.listdir(assets_dir) if not f.startswith('.')]
    total_size = sum(os.path.getsize(os.path.join(assets_dir, f)) 
                     for f in files if os.path.isfile(os.path.join(assets_dir, f)))
    subdirs = [d for d in os.listdir(assets_dir) if os.path.isdir(os.path.join(assets_dir, d))]
    print(f"[OK] client/_files/assets/ — {len(subdirs)} folders, {total_size:,} bytes")
    for sd in subdirs:
        count = len([f for f in os.listdir(os.path.join(assets_dir, sd))])
        print(f"   └─ {sd}/ ({count} files)")
else:
    errors.append(f"[FAIL] {assets_dir} not found")

# 4. Check PyInstaller spec
spec_path = os.path.join('app', 'build.spec')
if os.path.exists(spec_path):
    print("[OK] app/build.spec — exists")
else:
    errors.append(f"[FAIL] {spec_path} not found")

# 5. Check requirements.txt
req_path = os.path.join('app', 'requirements.txt')
if os.path.exists(req_path):
    with open(req_path) as f:
        lines = [l.strip() for l in f.readlines() if l.strip()]
    print(f"[OK] app/requirements.txt — {len(lines)} package(s)")
else:
    errors.append(f"[FAIL] {req_path} not found")

# 6. Verify webview (pywebview) is importable
try:
    import webview
    print("[OK] webview (pywebview) installed")
except ImportError:
    errors.append("[FAIL] webview (pywebview) not available")

try:
    import PyInstaller
    print("[OK] PyInstaller available")
except ImportError:
    errors.append("[FAIL] PyInstaller not available")

# Summary
print("\n" + "="*40)
if errors:
    print(f"\nFOUND {len(errors)} ERROR(S):\n")
    for e in errors:
        print(f"  {e}")
    print(f"\nPlease fix these before building.")
elif warnings:
    print(f"\nAll checks passed! {len(warnings)} warning(s)\n")
    for w in warnings:
        print(f"  [WARN] {w}")
else:
    print("\nALL CHECKS PASSED")
    print("\nTo build the .exe, run:")
    print("  pyinstaller app\\build.spec")
    print("\nOr double-click: build.bat")
