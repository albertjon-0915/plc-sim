"""
PLC Sim ESP32 Bridge — Desktop App
A native desktop application for the PLC Sim ladder logic simulator.

Usage:
  python client/main.py             # Run directly (development)
  dist\PLC Sim.exe   # Standalone app (no dependencies needed)

No terminal needed after building. Double-click to run.
"""

import sys
import os
import threading
import time
import webview
from http.server import HTTPServer, SimpleHTTPRequestHandler
from socketserver import ThreadingMixIn


# ── App Configuration ───────────────────────────────────────────────
APP_NAME = "PLC Sim ESP32 Bridge"
PORT = 8080
WINDOW_TITLE = APP_NAME


def get_base_dir():
    """Get the base directory where resources live."""
    if getattr(sys, 'frozen', False):
        # Running as PyInstaller bundle
        # Try exe directory first, then _MEIPASS
        exe_dir = os.path.dirname(os.path.abspath(sys.executable))
        if os.path.exists(os.path.join(exe_dir, 'index.html')):
            return exe_dir
        # Fallback to _MEIPASS
        return getattr(sys, '_MEIPASS', exe_dir)
    else:
        # Running from source (python client/main.py)
        return os.path.dirname(os.path.abspath(__file__))


def get_local_ip():
    """Get this computer's local IP on the network."""
    try:
        import socket
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))
            return s.getsockname()[0]
    except Exception:
        return "127.0.0.1"


class ThreadedHTTPServer(ThreadingMixIn, HTTPServer):
    """Handle each request in a new thread."""
    daemon_threads = True
    
    def log_request(self, *args, **kwargs):
        pass  # Silent mode


# ── JavaScript API bridge (injected into HTML) ──────────────────────
JAVASCRIPT_API = """
const desktopBridge = {
    
    saveSetting(key, value) {
        const settings = JSON.parse(localStorage.getItem('pockettplc-settings') || '{}');
        settings[key] = value;
        localStorage.setItem('pockettplc-settings', JSON.stringify(settings));
    },
    
    getSetting(key, defaultValue = null) {
        const settings = JSON.parse(localStorage.getItem('pockettplc-settings') || '{}');
        return key in settings ? settings[key] : defaultValue;
    },
    
    hasSavedIP() {
        return this.getSetting('last-ip', '') !== '';
    },
    
    getLastIP() {
        return this.getSetting('last-ip', '');
    },
    
    setLastIP(ip) {
        this.saveSetting('last-ip', ip);
        this.saveSetting('port', '81');
    }
};

// Auto-load last-used IP
if (desktopBridge.hasSavedIP()) {
    const ipInput = document.getElementById('esp32-ip');
    if (ipInput) ipInput.value = desktopBridge.getLastIP();
}
""";


# ── Main ─────────────────────────────────────────────────────────────
def main():
    base_dir = get_base_dir()
    
    # In frozen mode, index.html is alongside the .exe
    html_path = os.path.join(base_dir, 'index.html')
    
    # Verify files exist
    if not os.path.exists(html_path):
        print(f"\nERROR: Could not find index.html")
        print(f"Looking at: {html_path}")
        print("\nMake sure index.html is next to the .exe file.")
        input("Press Enter to exit...")
        sys.exit(1)
    
    # Change working directory so relative asset paths resolve
    os.chdir(base_dir)
    
    local_ip = get_local_ip()
    url = f"http://localhost:{PORT}"
    network_url = f"http://{local_ip}:{PORT}"
    
    print(f"\n  {APP_NAME}")
    print(f"  Starting server...\n")
    
    # ── Start HTTP Server ──────────────────────────────────────────
    server = ThreadedHTTPServer(("0.0.0.0", PORT), SimpleHTTPRequestHandler)
    server_thread = threading.Thread(target=server.serve_forever, daemon=True)
    server_thread.start()
    
    time.sleep(0.5)  # Let server initialize
    
    try:
        # ── Create Desktop Window ──────────────────────────────────
        window = webview.create_window(
            title=WINDOW_TITLE,
            url=url,
            width=950,
            height=700,
            min_size=(760, 550),
            resizable=True,
            background_color='#ffffff',
        )
        
        # Inject our JS bridge once the page has finished loading.
        # evaluate_js() needs a running window, so it must NOT be called
        # before webview.start().
        window.events.loaded += lambda: window.evaluate_js(JAVASCRIPT_API)

        webview.start()
        
    except Exception as e:
        print(f"\nERROR starting window:")
        print(f"  {e}")
        print("\nIf you see 'WebView2 not found':")
        print("  Install Edge WebView2 Runtime from Microsoft")
        print("  Or run Windows Update to get it.")
        input("\nPress Enter to exit...")
        sys.exit(1)
    finally:
        server.shutdown()


if __name__ == "__main__":
    main()
