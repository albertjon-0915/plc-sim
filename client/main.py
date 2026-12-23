"""PLC Sim ESP32 Bridge — desktop app.

Serves client/index.html over localhost and opens it in a pywebview window.
The ladder simulator runs entirely in the browser; this host only provides a
local HTTP server so the page can load its assets and open WebSockets.

Usage (from the project root):
    pip install -r client/files/requirements.txt
    python client/main.py

Built app:
    dist\\PLC_Sim_ESP32_Bridge\\PLC_Sim_ESP32_Bridge.exe
    (a console window stays open while the app runs)
"""

import os
import sys
import threading
import webview
from http.server import HTTPServer, SimpleHTTPRequestHandler
from socketserver import ThreadingMixIn

PORT = 8080
WINDOW_TITLE = "PLC Sim ESP32 Bridge"


def get_base_dir():
    """Directory containing index.html and the assets folder."""
    if getattr(sys, "frozen", False):
        exe_dir = os.path.dirname(os.path.abspath(sys.executable))
        if os.path.exists(os.path.join(exe_dir, "index.html")):
            return exe_dir
        # Single-file PyInstaller build: resources were extracted here.
        return getattr(sys, "_MEIPASS", exe_dir)
    return os.path.dirname(os.path.abspath(__file__))


class SilentHTTPServer(ThreadingMixIn, HTTPServer):
    """Threaded static file server without request logging."""

    daemon_threads = True

    def log_request(self, *args, **kwargs):
        pass


def main():
    base_dir = get_base_dir()
    html_path = os.path.join(base_dir, "index.html")

    if not os.path.exists(html_path):
        print(f"\nERROR: index.html not found at {html_path}")
        print("Run the .exe from its folder (which also contains index.html and assets/).")
        input("Press Enter to exit...")
        sys.exit(1)

    # SimpleHTTPRequestHandler serves the current working directory.
    os.chdir(base_dir)
    url = f"http://127.0.0.1:{PORT}"

    print(f"\n  {WINDOW_TITLE}")
    print(f"  Serving {html_path} at {url}\n")

    try:
        server = SilentHTTPServer(("127.0.0.1", PORT), SimpleHTTPRequestHandler)
    except OSError as exc:
        print(f"ERROR: cannot start the local server on port {PORT}: {exc}")
        print("Close the other PLC Sim window (or the app using port 8080) and try again.")
        input("Press Enter to exit...")
        sys.exit(1)

    server_thread = threading.Thread(target=server.serve_forever, daemon=True)
    server_thread.start()

    try:
        webview.create_window(
            title=WINDOW_TITLE,
            url=url,
            width=950,
            height=700,
            min_size=(760, 550),
            resizable=True,
            background_color="#ffffff",
        )
        webview.start()
    except Exception as exc:
        print(f"\nERROR starting the window: {exc}")
        print("\nIf WebView2 is missing, install the Edge WebView2 Runtime.")
        input("Press Enter to exit...")
        sys.exit(1)
    finally:
        server.shutdown()
        server.server_close()


if __name__ == "__main__":
    main()
