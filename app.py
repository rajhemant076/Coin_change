"""
================================================================================
app.py  —  Python/Flask REST API Bridge for Coin Change C Solver
================================================================================
Routes:
  GET  /              → serve index.html
  POST /api/solve     → compile (if needed) + run coinchange.c, return JSON
  GET  /api/health    → health-check endpoint

Dependencies:
  pip install flask flask-cors

Run:
  python app.py
  Server starts at http://localhost:5000
================================================================================
"""

import os
import sys
import json
import time
import platform
import subprocess
import threading

from flask import Flask, request, jsonify, send_from_directory
from flask_cors import CORS

# ── Configuration ────────────────────────────────────────────────────────────

BASE_DIR    = os.path.dirname(os.path.abspath(__file__))
C_SRC       = os.path.join(BASE_DIR, "coinchange.c")
EXE_WIN     = os.path.join(BASE_DIR, "coinchange.exe")
EXE_LINUX   = os.path.join(BASE_DIR, "coinchange")
IS_WINDOWS  = platform.system() == "Windows"
EXE_PATH    = EXE_WIN if IS_WINDOWS else EXE_LINUX

# ── Compile lock (prevent race conditions on first request) ───────────────────
_compile_lock = threading.Lock()
# Treat pre-built binary (copied by Docker) as already compiled
_compiled     = os.path.isfile(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                               "coinchange" if platform.system() != "Windows" else "coinchange.exe"))

app = Flask(__name__, static_folder=BASE_DIR, static_url_path="")
CORS(app)   # Allow cross-origin requests from the frontend

# ── Helpers ──────────────────────────────────────────────────────────────────

def compile_c() -> dict:
    """
    Compile coinchange.c using gcc, OR use a pre-built binary.

    On Render/Docker the binary is already compiled in the builder stage
    and copied to the working directory — gcc is NOT available at runtime.
    This function gracefully falls back to the pre-built binary.

    Returns {"ok": True} or {"ok": False, "error": "..."}
    """
    global _compiled

    # ── Case 1: already compiled this session ─────────────────────────────────
    if _compiled and os.path.isfile(EXE_PATH):
        return {"ok": True}

    # ── Case 2: pre-built binary exists (Docker / Render) — no gcc needed ─────
    if os.path.isfile(EXE_PATH):
        # Ensure the binary is executable (Linux Docker images may lack +x)
        if not IS_WINDOWS:
            try:
                os.chmod(EXE_PATH, 0o755)
            except OSError:
                pass
        _compiled = True
        return {"ok": True}

    # ── Case 3: try to compile from source (local dev with gcc installed) ──────
    if not os.path.isfile(C_SRC):
        return {"ok": False, "error": f"Neither pre-built binary nor source found at {BASE_DIR}"}

    cmd = ["gcc", "-O2", "-o", EXE_PATH, C_SRC, "-lm"]
    try:
        result = subprocess.run(
            cmd, capture_output=True, text=True, timeout=30
        )
        if result.returncode != 0:
            return {"ok": False, "error": result.stderr.strip()}
        _compiled = True
        return {"ok": True}
    except FileNotFoundError:
        return {"ok": False, "error": "gcc not found and no pre-built binary exists."}
    except subprocess.TimeoutExpired:
        return {"ok": False, "error": "Compilation timed out."}


def run_c(payload: dict) -> dict:
    """
    Run the compiled binary with JSON payload piped to stdin.
    Returns parsed JSON result or raises RuntimeError.
    """
    inp = json.dumps(payload)
    try:
        proc = subprocess.run(
            [EXE_PATH],
            input=inp,
            capture_output=True,
            text=True,
            timeout=10
        )
        if proc.returncode != 0:
            raise RuntimeError(proc.stderr.strip() or "Binary execution failed.")
        raw = proc.stdout.strip()
        if not raw:
            raise RuntimeError("Empty output from solver.")
        return json.loads(raw)
    except subprocess.TimeoutExpired:
        raise RuntimeError("Solver timed out (limit: 10 s).")
    except json.JSONDecodeError as e:
        raise RuntimeError(f"JSON parse error: {e} | raw: {proc.stdout[:200]}")


# ── Routes ────────────────────────────────────────────────────────────────────

@app.route("/")
def index():
    """Serve the frontend."""
    return send_from_directory(BASE_DIR, "index.html")


@app.route("/api/health")
def health():
    """Quick health-check."""
    return jsonify({"status": "ok", "platform": platform.system()})


@app.route("/api/solve", methods=["POST"])
def solve():
    """
    Main solve endpoint.
    Expects JSON body:
        {
            "coins":  [int, ...],   // coin denominations
            "amount": int,          // target amount
            "mode":   "min" | "ways" | "both"
        }
    Returns the C program's JSON output enriched with server metadata.
    """
    # ── Parse & validate request ──────────────────────────────────────────────
    try:
        body = request.get_json(force=True)
    except Exception:
        return jsonify({"error": "Invalid JSON body."}), 400

    coins  = body.get("coins", [])
    amount = body.get("amount", -1)
    mode   = body.get("mode", "both")

    if not isinstance(coins, list) or len(coins) == 0:
        return jsonify({"error": "Provide at least one coin denomination."}), 400

    if not all(isinstance(c, int) and c > 0 for c in coins):
        return jsonify({"error": "All coin values must be positive integers."}), 400

    if len(coins) > 200:
        return jsonify({"error": "Maximum 200 coin denominations allowed."}), 400

    if not isinstance(amount, int) or amount < 0 or amount > 100000:
        return jsonify({"error": "Amount must be an integer between 0 and 100000."}), 400

    if mode not in ("min", "ways", "both"):
        return jsonify({"error": "mode must be 'min', 'ways', or 'both'."}), 400

    # ── Compile (thread-safe, once per server lifetime) ───────────────────────
    with _compile_lock:
        compile_result = compile_c()
    if not compile_result["ok"]:
        return jsonify({
            "error": f"Compilation failed: {compile_result['error']}"
        }), 500

    # ── Execute ───────────────────────────────────────────────────────────────
    server_start = time.perf_counter()
    try:
        result = run_c({"coins": coins, "amount": amount, "mode": mode})
    except RuntimeError as e:
        return jsonify({"error": str(e)}), 500

    result["serverTimeMs"] = round((time.perf_counter() - server_start) * 1000, 3)
    result["coins"] = coins  # echo back for frontend convenience
    return jsonify(result)


# ── Entry point ───────────────────────────────────────────────────────────────

if __name__ == "__main__":
    print("=" * 60)
    print("  Coin Change Solver — Python/Flask Bridge")
    print(f"  Platform : {platform.system()}")
    print(f"  C Source : {C_SRC}")
    print(f"  Binary   : {EXE_PATH}")
    port = int(os.environ.get("PORT", 5000))
    print(f"  URL      : http://localhost:{port}")
    print("=" * 60)

    # Pre-compile on startup
    with _compile_lock:
        res = compile_c()
    if res["ok"]:
        print("  [OK] C binary compiled successfully.\n")
    else:
        print(f"  [WARN] Compilation failed: {res['error']}")
        print("  The server will retry compilation on first request.\n")

    app.run(host="0.0.0.0", port=port, debug=False)
