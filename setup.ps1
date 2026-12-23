# Setup script for PickettPLC ESP32 I/O Bridge project
# Run this once after cloning or creating the project

echo "=== PickettPLC ESP32 I/O Bridge - Project Setup ==="
echo ""

# 1. Install git hooks
echo "[1/4] Installing git hooks..."
if [ -d ".git" ]; then
    cp git-hooks/pre-commit .git/hooks/pre-commit 2>/dev/null
    cp git-hooks/post-merge .git/hooks/post-merge 2>/dev/null
    echo "   ✅ Git hooks installed."
else
    echo "   ⚠️  Not a git repo. Skipping hooks install."
fi

# 2. Create Arduino library reference file
echo "[2/4] Creating library requirements..."
cat > lib_requirements.txt << 'EOF'
WiFiManager by Tom Igoe (latest)
WebSockets by Markus Sattler (latest)
ESP32 Boards by Espressif Systems (in boards manager, not a library)
EOF
echo "   ✅ Library requirements saved to lib_requirements.txt"

# 3. Verify platformio.ini exists
if [ -f "platformio.ini" ]; then
    echo "[3/4] PlatformIO config found."
else
    echo "[3/4] No platformio.ini. Using Arduino IDE only."
fi

echo ""
echo "=== Setup Complete! ==="
echo ""
echo "Next steps:"
echo "  1. Open src/PickettPLC_ESP32_Bridge.ino in Arduino IDE"
echo "  2. Install libraries: WiFiManager + WebSockets"
echo "  3. Set Tools > Board to your ESP32 variant"
echo "  4. Upload and configure WiFi via captive portal"
echo ""
echo "For PlatformIO users:"
echo "  pio run --environment esp32dev"
echo "  pio run --environment esp32c3"
echo "  pio run --environment esp32s3"
