"""
Intelligent Traffic Management - Ingestion API
------------------------------------------------
- بيستقبل بيانات من ESP32 عبر POST /api/traffic-data
- بيخزن البيانات في SQLite (قاعدة بيانات بسيطة محليًا)
- بيعرض /metrics بصيغة يفهمها Prometheus
- بيعرض /api/traffic-data (GET) لأي داشبورد مخصص لو احتجت
"""

import sqlite3
import time
from datetime import datetime
from flask import Flask, request, jsonify, Response

app = Flask(__name__)
DB_PATH = "traffic_data.db"
DIRECTIONS = ["north", "east", "south", "west"]

# ---------------- قاعدة البيانات ----------------
def init_db():
    conn = sqlite3.connect(DB_PATH)
    conn.execute("""
        CREATE TABLE IF NOT EXISTS traffic_readings (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            direction TEXT NOT NULL,
            car_count INTEGER NOT NULL,
            timestamp TEXT NOT NULL
        )
    """)
    conn.commit()
    conn.close()

def save_reading(direction, count):
    conn = sqlite3.connect(DB_PATH)
    conn.execute(
        "INSERT INTO traffic_readings (direction, car_count, timestamp) VALUES (?, ?, ?)",
        (direction, count, datetime.utcnow().isoformat())
    )
    conn.commit()
    conn.close()

def get_latest_readings():
    conn = sqlite3.connect(DB_PATH)
    latest = {}
    for d in DIRECTIONS:
        row = conn.execute(
            "SELECT car_count, timestamp FROM traffic_readings WHERE direction=? ORDER BY id DESC LIMIT 1",
            (d,)
        ).fetchone()
        latest[d] = {"car_count": row[0], "timestamp": row[1]} if row else {"car_count": 0, "timestamp": None}
    conn.close()
    return latest

# ---------------- Endpoints ----------------

@app.route("/health", methods=["GET"])
def health():
    """Health check - يفيد في Kubernetes liveness/readiness probes"""
    return jsonify({"status": "ok"}), 200

@app.route("/api/traffic-data", methods=["POST"])
def receive_traffic_data():
    """
    الـ endpoint اللي ESP32 هيبعتله بيانات زي:
    {"north": 5, "east": 2, "south": 8, "west": 1}
    """
    data = request.get_json(silent=True)
    if not data:
        return jsonify({"error": "بيانات JSON مطلوبة"}), 400

    saved = {}
    for direction in DIRECTIONS:
        if direction in data:
            count = int(data[direction])
            save_reading(direction, count)
            saved[direction] = count

    if not saved:
        return jsonify({"error": "مفيش اتجاهات صحيحة في البيانات"}), 400

    return jsonify({"message": "تم الحفظ", "data": saved}), 201

@app.route("/api/traffic-data", methods=["GET"])
def get_traffic_data():
    """يرجع آخر قراءة لكل اتجاه - مفيد لأي داشبورد مخصص"""
    return jsonify(get_latest_readings()), 200

@app.route("/metrics", methods=["GET"])
def metrics():
    """
    يعرض البيانات بصيغة Prometheus text format عشان
    Prometheus يقدر يعمل لها scrape مباشرة
    """
    readings = get_latest_readings()
    lines = [
        "# HELP traffic_car_count عدد السيارات في آخر قراءة لكل اتجاه",
        "# TYPE traffic_car_count gauge"
    ]
    for direction, info in readings.items():
        lines.append(f'traffic_car_count{{direction="{direction}"}} {info["car_count"]}')
    return Response("\n".join(lines) + "\n", mimetype="text/plain")

# ---------------- تشغيل السيرفر ----------------
if __name__ == "__main__":
    init_db()
    app.run(host="0.0.0.0", port=5000, debug=True)
