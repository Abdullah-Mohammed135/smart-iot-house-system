from flask import Flask, render_template, request, jsonify
from functools import wraps
import requests
import sqlite3
from datetime import datetime, timedelta, timezone
import jwt

app = Flask(__name__)

# ================= CONFIG =================
ESP32_IP = "10.156.123.250"   # change to your ESP32 IP
DB_NAME = "database.db"

USERNAME = "admin"
PASSWORD = "123456"

JWT_SECRET = "change-this-to-a-strong-secret-key"
JWT_ALGORITHM = "HS256"
JWT_EXPIRES_HOURS = 12

# ================= DATABASE =================
def get_db_connection():
    conn = sqlite3.connect(DB_NAME)
    conn.row_factory = sqlite3.Row
    return conn

def log_action(device, action, value):
    conn = get_db_connection()
    conn.execute(
        "INSERT INTO logs (device, action, value, timestamp) VALUES (?, ?, ?, ?)",
        (device, action, value, datetime.now().strftime("%Y-%m-%d %H:%M:%S"))
    )
    conn.commit()
    conn.close()

def save_sensor_history(temp, hum):
    conn = get_db_connection()

    last = conn.execute(
        "SELECT timestamp FROM sensor_history ORDER BY id DESC LIMIT 1"
    ).fetchone()

    should_insert = True
    now = datetime.now()

    if last:
        try:
            last_dt = datetime.strptime(last["timestamp"], "%Y-%m-%d %H:%M:%S")
            if (now - last_dt).total_seconds() < 60:
                should_insert = False
        except Exception:
            should_insert = True

    if should_insert:
        conn.execute(
            "INSERT INTO sensor_history (temperature, humidity, timestamp) VALUES (?, ?, ?)",
            (temp, hum, now.strftime("%Y-%m-%d %H:%M:%S"))
        )
        conn.commit()

    conn.close()

# ================= JWT =================
def create_token(username):
    payload = {
        "sub": username,
        "iat": datetime.now(timezone.utc),
        "exp": datetime.now(timezone.utc) + timedelta(hours=JWT_EXPIRES_HOURS)
    }
    return jwt.encode(payload, JWT_SECRET, algorithm=JWT_ALGORITHM)

def token_required(f):
    @wraps(f)
    def wrapped(*args, **kwargs):
        auth_header = request.headers.get("Authorization", "")

        if not auth_header.startswith("Bearer "):
            return jsonify({"success": False, "error": "Missing token"}), 401

        token = auth_header.split(" ", 1)[1].strip()

        try:
            decoded = jwt.decode(token, JWT_SECRET, algorithms=[JWT_ALGORITHM])
            request.user = decoded["sub"]
        except jwt.ExpiredSignatureError:
            return jsonify({"success": False, "error": "Token expired"}), 401
        except jwt.InvalidTokenError:
            return jsonify({"success": False, "error": "Invalid token"}), 401

        return f(*args, **kwargs)

    return wrapped

# ================= ESP32 =================
def esp32_get(path, params=None):
    url = f"http://{ESP32_IP}{path}"
    response = requests.get(url, params=params, timeout=0.8)
    response.raise_for_status()
    return response

# ================= PAGE ROUTES =================
@app.route("/")
def index():
    return render_template("index.html")

@app.route("/login")
def login_page():
    return render_template("login.html")

@app.route("/stats")
def stats():
    return render_template("stats.html")

@app.route("/about")
def about():
    return render_template("about.html")

@app.route("/activity")
def activity():
    return render_template("activity.html")

# ================= AUTH API =================
@app.route("/api/login", methods=["POST"])
def api_login():
    try:
        data = request.get_json() or {}
        username = data.get("username", "")
        password = data.get("password", "")

        if username == USERNAME and password == PASSWORD:
            token = create_token(username)
            return jsonify({
                "success": True,
                "token": token,
                "message": "Login successful"
            })

        return jsonify({
            "success": False,
            "error": "Invalid username or password"
        }), 401

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/verify", methods=["GET"])
@token_required
def api_verify():
    return jsonify({
        "success": True,
        "user": getattr(request, "user", "unknown")
    })

# ================= STATUS API =================
@app.route("/api/status")
@token_required
def api_status():
    try:
        response = esp32_get("/status")
        data = response.json()

        temp = float(data.get("temperature", -1))
        hum = float(data.get("humidity", -1))

        if temp >= 0 and hum >= 0:
            save_sensor_history(temp, hum)

        return jsonify(data)

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

# ================= CONTROL API =================
@app.route("/api/mode", methods=["POST"])
@token_required
def api_mode():
    try:
        data = request.get_json() or {}
        auto = int(data.get("auto", 1))

        response = esp32_get("/mode", {"auto": auto})
        log_action("mode", "set", "auto" if auto else "manual")

        return jsonify({
            "success": True,
            "message": response.text
        })

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/relay", methods=["POST"])
@token_required
def api_relay():
    try:
        data = request.get_json() or {}
        state = data.get("state", "off")

        response = esp32_get("/relay", {"state": state})
        log_action("relay", "set", state)

        return jsonify({
            "success": True,
            "message": response.text
        })

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/buzzer", methods=["POST"])
@token_required
def api_buzzer():
    try:
        data = request.get_json() or {}
        state = data.get("state", "off")

        response = esp32_get("/buzzer", {"state": state})
        log_action("buzzer", "set", state)

        return jsonify({
            "success": True,
            "message": response.text
        })

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/servo1", methods=["POST"])
@token_required
def api_servo1():
    try:
        data = request.get_json() or {}
        angle = max(0, min(180, int(data.get("angle", 0))))

        response = esp32_get("/servo1", {"angle": angle})
        log_action("servo1", "move", str(angle))

        return jsonify({
            "success": True,
            "message": response.text,
            "angle": angle
        })

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/servo2", methods=["POST"])
@token_required
def api_servo2():
    try:
        data = request.get_json() or {}
        angle = max(0, min(180, int(data.get("angle", 0))))

        response = esp32_get("/servo2", {"angle": angle})
        log_action("servo2", "move", str(angle))

        return jsonify({
            "success": True,
            "message": response.text,
            "angle": angle
        })

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/rgb", methods=["POST"])
@token_required
def api_rgb():
    try:
        data = request.get_json() or {}
        r = max(0, min(255, int(data.get("r", 0))))
        g = max(0, min(255, int(data.get("g", 0))))
        b = max(0, min(255, int(data.get("b", 0))))

        response = esp32_get("/rgb", {"r": r, "g": g, "b": b})
        log_action("rgb", "set", f"R:{r} G:{g} B:{b}")

        return jsonify({
            "success": True,
            "message": response.text
        })

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

# ================= DATA API =================
@app.route("/api/logs")
@token_required
def api_logs():
    try:
        conn = get_db_connection()
        rows = conn.execute(
            "SELECT device, action, value, timestamp FROM logs ORDER BY id DESC LIMIT 100"
        ).fetchall()
        conn.close()

        return jsonify([dict(r) for r in rows])

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

@app.route("/api/history")
@token_required
def api_history():
    try:
        minutes = int(request.args.get("minutes", 10))
        minutes = max(1, min(1440, minutes))

        conn = get_db_connection()
        rows = conn.execute(
            """
            SELECT temperature, humidity, timestamp
            FROM sensor_history
            WHERE timestamp >= datetime('now', ?)
            ORDER BY timestamp ASC
            """,
            (f"-{minutes} minutes",)
        ).fetchall()
        conn.close()

        return jsonify([dict(r) for r in rows])

    except Exception as e:
        return jsonify({"success": False, "error": str(e)}), 500

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000, debug=True)