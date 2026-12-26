"""PLC Sim ESP32 Bridge — desktop app.

Serves client/index.html over localhost and opens it in a pywebview window.
The ladder simulator runs entirely in the browser; this host only provides a
local HTTP server so the page can load its assets and open WebSockets.

Usage (from the project root):
    pip install -r client/files/requirements.txt
    python client/main.py

Built app:
    client\\PLC_Sim_ESP32_Bridge.exe  (made by build.bat)

The built app has no console, so sys.stdout and sys.stderr are None there:
report problems with show_error(), not print().
"""

import ctypes
import json
import os
import sys
import threading
import webview
from functools import partial
from ctypes import wintypes
from http.server import HTTPServer, SimpleHTTPRequestHandler
from socketserver import ThreadingMixIn

PORT = 8080
WINDOW_TITLE = "PLC Sim ESP32 Bridge"
# Programs saved in the app live here. Reinstalling or upgrading keeps them.
DATA_DIR = os.path.join(os.environ.get("LOCALAPPDATA", os.path.expanduser("~")), "PLC Sim Data")
WINDOW_FILE = os.path.join(DATA_DIR, "window.json")
APP_MUTEX = "PLC_Sim_ESP32_Bridge_Running"  # same name as AppMutex in installer.iss


def get_base_dir():
    """Directory containing index.html and the assets folder."""
    if getattr(sys, "frozen", False):
        exe_dir = os.path.dirname(os.path.abspath(sys.executable))
        if os.path.exists(os.path.join(exe_dir, "index.html")):
            return exe_dir
        # Single-file PyInstaller build: resources were extracted here.
        return getattr(sys, "_MEIPASS", exe_dir)
    return os.path.dirname(os.path.abspath(__file__))


class LocalHTTPServer(ThreadingMixIn, HTTPServer):
    """Threaded static file server."""

    daemon_threads = True
    # On Windows, address reuse lets two running copies share the port. Turn it
    # off so a second copy fails to bind and we can detect it.
    allow_reuse_address = False


class QuietHandler(SimpleHTTPRequestHandler):
    """Static file handler without logging (stderr is None without a console)."""

    def end_headers(self):
        # The browser profile is kept between runs; without this, an upgraded
        # app could still show the old page from its cache.
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *args):
        pass


def show_error(message):
    """Show an error dialog."""
    ctypes.windll.user32.MessageBoxW(None, message, WINDOW_TITLE, 0x10)


def focus_running_app():
    """Bring an already open app window to the front. False if there is none."""
    user32 = ctypes.windll.user32
    user32.FindWindowW.restype = ctypes.c_void_p
    hwnd = ctypes.c_void_p(user32.FindWindowW(None, WINDOW_TITLE))
    if not hwnd:
        return False
    if user32.IsIconic(hwnd):
        user32.ShowWindow(hwnd, 9)  # SW_RESTORE
    user32.SetForegroundWindow(hwnd)
    return True


def load_window_state():
    """How the window was left: {"maximized": bool, "rect": [left, top, right, bottom]}."""
    try:
        with open(WINDOW_FILE, encoding="utf-8") as file:
            state = json.load(file)
        rect = state.get("rect")
        if not (isinstance(rect, list) and len(rect) == 4 and all(isinstance(n, int) for n in rect)):
            rect = None
        return {"maximized": bool(state.get("maximized", True)), "rect": rect}
    except (OSError, ValueError, AttributeError):
        return {"maximized": True, "rect": None}  # first start


def remember_window(window, state):
    """Restore the size and place of a normal window, and save them on closing."""
    user32 = ctypes.windll.user32

    def hwnd():
        return wintypes.HWND(window.native.Handle.ToInt64())

    def restore():
        if state["maximized"] or not state["rect"]:
            return
        rect = wintypes.RECT(*state["rect"])
        # Skip a place on a screen that is no longer connected.
        user32.MonitorFromRect.restype = ctypes.c_void_p
        if user32.MonitorFromRect(ctypes.byref(rect), 0):
            no_zorder_no_activate = 0x0004 | 0x0010
            user32.SetWindowPos(hwnd(), None, rect.left, rect.top, rect.right - rect.left,
                                rect.bottom - rect.top, no_zorder_no_activate)

    def save():
        if not user32.IsIconic(hwnd()):  # a minimized window keeps its earlier state
            state["maximized"] = bool(user32.IsZoomed(hwnd()))
            if not state["maximized"]:
                rect = wintypes.RECT()
                user32.GetWindowRect(hwnd(), ctypes.byref(rect))
                state["rect"] = [rect.left, rect.top, rect.right, rect.bottom]
        try:
            os.makedirs(DATA_DIR, exist_ok=True)
            with open(WINDOW_FILE, "w", encoding="utf-8") as file:
                json.dump(state, file)
        except OSError:
            pass  # not worth stopping the app from closing

    window.events.before_show += restore
    window.events.closing += save


def main():
    base_dir = get_base_dir()
    html_path = os.path.join(base_dir, "index.html")

    if not os.path.exists(html_path):
        show_error(f"index.html was not found at:\n{html_path}\n\nPlease reinstall PLC Sim.")
        sys.exit(1)

    # Lets the installer see that the app is open. Windows frees it on exit.
    ctypes.windll.kernel32.CreateMutexW(None, False, APP_MUTEX)

    # Pass the folder instead of using os.chdir(): WebView2 processes inherit the
    # working directory and could keep PyInstaller's temp folder from being deleted.
    handler = partial(QuietHandler, directory=base_dir)
    url = f"http://127.0.0.1:{PORT}"

    try:
        server = LocalHTTPServer(("127.0.0.1", PORT), handler)
    except OSError as exc:
        if focus_running_app():
            return
        show_error(
            f"Another program is using port {PORT}, which this app needs.\n"
            f"Close that program and try again.\n\n{exc}"
        )
        sys.exit(1)

    server_thread = threading.Thread(target=server.serve_forever, daemon=True)
    server_thread.start()

    try:
        state = load_window_state()
        window = webview.create_window(
            title=WINDOW_TITLE,
            url=url,
            width=1280,
            height=800,
            maximized=state["maximized"],
            min_size=(760, 550),
            resizable=True,
            background_color="#ffffff",
        )
        remember_window(window, state)
        # Private mode would forget saved programs when the window closes.
        webview.start(private_mode=False, storage_path=DATA_DIR)
    except Exception as exc:
        show_error(
            f"The app window could not be opened:\n{exc}\n\n"
            "If WebView2 is missing, reinstall PLC Sim."
        )
        sys.exit(1)
    finally:
        server.shutdown()
        server.server_close()


if __name__ == "__main__":
    main()
