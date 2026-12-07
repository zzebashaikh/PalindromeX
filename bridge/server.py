#!/usr/bin/env python3
"""
PalindromeX — local HTTP bridge (Phase 3.2)

Serves the future frontend from web/ and forwards POST /analyze to the
compiled C++ binary build/analyze_json. Python 3 standard library only.
No algorithm logic lives here.
"""

from __future__ import annotations

import json
import signal
import subprocess
import sys
import threading
from http import HTTPStatus
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any, Optional, Tuple
from urllib.parse import urlparse

# ---------------------------------------------------------------------------
# Configuration (fixed paths — never taken from the HTTP request)
# ---------------------------------------------------------------------------

HOST = "127.0.0.1"
PORT = 8765
MAX_TEXT_LENGTH = 100_000
ANALYZE_TIMEOUT_SECONDS = 10

PROJECT_ROOT = Path(__file__).resolve().parent.parent
WEB_DIR = PROJECT_ROOT / "web"
ANALYZE_JSON = PROJECT_ROOT / "build" / "analyze_json"


def error_body(message: str) -> bytes:
    return json.dumps({"error": message}).encode("utf-8")


def run_analyze_json(
    text: str, include_trace: bool = False
) -> Tuple[Optional[dict], Optional[str], int]:
    """
    Invoke build/analyze_json with text on stdin.

    When include_trace is True, pass the fixed --trace flag only.
    Never accepts arbitrary argv from the HTTP request.

    Returns (parsed_json, error_message, http_status_hint).
    Never uses shell=True; executable path is fixed.
    """
    if not ANALYZE_JSON.is_file():
        return (
            None,
            "Analysis binary is not available. Build the project first "
            "(cmake --build build).",
            HTTPStatus.SERVICE_UNAVAILABLE,
        )

    # Fixed argument list — never interpolated from user input.
    command = [str(ANALYZE_JSON)]
    if include_trace:
        command.append("--trace")

    try:
        completed = subprocess.run(
            command,
            input=text.encode("utf-8"),
            capture_output=True,
            timeout=ANALYZE_TIMEOUT_SECONDS,
            shell=False,
            check=False,
        )
    except subprocess.TimeoutExpired:
        return (
            None,
            "Analysis timed out.",
            HTTPStatus.GATEWAY_TIMEOUT,
        )
    except OSError:
        return (
            None,
            "Failed to start the analysis binary.",
            HTTPStatus.INTERNAL_SERVER_ERROR,
        )

    if completed.returncode != 0:
        return (
            None,
            "Analysis binary returned an error.",
            HTTPStatus.BAD_GATEWAY,
        )

    stdout = completed.stdout.decode("utf-8", errors="replace").strip()
    if not stdout:
        return (
            None,
            "Analysis binary produced no output.",
            HTTPStatus.BAD_GATEWAY,
        )

    try:
        payload = json.loads(stdout)
    except json.JSONDecodeError:
        return (
            None,
            "Analysis binary produced invalid JSON.",
            HTTPStatus.BAD_GATEWAY,
        )

    if not isinstance(payload, dict):
        return (
            None,
            "Analysis binary produced unexpected JSON.",
            HTTPStatus.BAD_GATEWAY,
        )

    return payload, None, HTTPStatus.OK


class PalindromeXHandler(SimpleHTTPRequestHandler):
    """Serve web/ statically; handle POST /analyze via C++."""

    def __init__(self, *args: Any, **kwargs: Any) -> None:
        super().__init__(*args, directory=str(WEB_DIR), **kwargs)

    def log_message(self, fmt: str, *args: Any) -> None:
        sys.stderr.write("%s - %s\n" % (self.address_string(), fmt % args))

    def _send_json(self, status: int, payload: dict) -> None:
        body = json.dumps(payload).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _send_error_json(self, status: int, message: str) -> None:
        self._send_json(status, {"error": message})

    def do_POST(self) -> None:
        parsed = urlparse(self.path)
        if parsed.path != "/analyze":
            self._send_error_json(HTTPStatus.NOT_FOUND, "Not found.")
            return

        length_header = self.headers.get("Content-Length")
        if length_header is None:
            self._send_error_json(
                HTTPStatus.LENGTH_REQUIRED, "Content-Length header is required."
            )
            return

        try:
            content_length = int(length_header)
        except ValueError:
            self._send_error_json(
                HTTPStatus.BAD_REQUEST, "Invalid Content-Length header."
            )
            return

        if content_length < 0:
            self._send_error_json(
                HTTPStatus.BAD_REQUEST, "Invalid Content-Length header."
            )
            return

        # Bound request body size (JSON envelope overhead + max text).
        max_body = MAX_TEXT_LENGTH + 4096
        if content_length > max_body:
            self._send_error_json(
                HTTPStatus.REQUEST_ENTITY_TOO_LARGE,
                "Request body is too large.",
            )
            return

        raw = self.rfile.read(content_length)

        try:
            request_json = json.loads(raw.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            self._send_error_json(HTTPStatus.BAD_REQUEST, "Request must be valid JSON.")
            return

        if not isinstance(request_json, dict):
            self._send_error_json(
                HTTPStatus.BAD_REQUEST, "Request JSON must be an object."
            )
            return

        if "text" not in request_json:
            self._send_error_json(
                HTTPStatus.BAD_REQUEST, "Missing required field: text."
            )
            return

        text = request_json["text"]
        if not isinstance(text, str):
            self._send_error_json(
                HTTPStatus.BAD_REQUEST, "Field 'text' must be a string."
            )
            return

        if len(text) > MAX_TEXT_LENGTH:
            self._send_error_json(
                HTTPStatus.REQUEST_ENTITY_TOO_LARGE,
                f"text exceeds maximum length of {MAX_TEXT_LENGTH} characters.",
            )
            return

        include_trace = False
        if "trace" in request_json:
            if not isinstance(request_json["trace"], bool):
                self._send_error_json(
                    HTTPStatus.BAD_REQUEST, "Field 'trace' must be a boolean."
                )
                return
            include_trace = request_json["trace"]

        result, err, status = run_analyze_json(text, include_trace=include_trace)
        if err is not None:
            self._send_error_json(status, err)
            return

        assert result is not None
        self._send_json(HTTPStatus.OK, result)

    def do_GET(self) -> None:
        # Static files from web/ (same origin as /analyze).
        super().do_GET()

    def do_HEAD(self) -> None:
        super().do_HEAD()


def main() -> int:
    if not WEB_DIR.is_dir():
        print(f"error: web directory not found: {WEB_DIR}", file=sys.stderr)
        return 1

    if not ANALYZE_JSON.is_file():
        print(
            f"warning: {ANALYZE_JSON} not found.\n"
            "         Build first: cmake -S . -B build && cmake --build build",
            file=sys.stderr,
        )

    server = ThreadingHTTPServer((HOST, PORT), PalindromeXHandler)
    server.daemon_threads = True

    def _request_shutdown(signum: int, frame: Any) -> None:
        del signum, frame
        print("\nShutting down PalindromeX bridge...")
        # shutdown() must not run on the serve_forever thread.
        threading.Thread(target=server.shutdown, daemon=True).start()

    signal.signal(signal.SIGINT, _request_shutdown)
    if hasattr(signal, "SIGTERM"):
        signal.signal(signal.SIGTERM, _request_shutdown)

    print("PalindromeX bridge")
    print(f"  Frontend : http://{HOST}:{PORT}/  (serving {WEB_DIR})")
    print(f"  Analyze  : POST http://{HOST}:{PORT}/analyze")
    print(f"  Binary   : {ANALYZE_JSON}")
    print("  Press Ctrl+C to stop.")

    try:
        server.serve_forever()
    finally:
        server.server_close()

    return 0


if __name__ == "__main__":
    sys.exit(main())
