from datetime import datetime, timezone
from pathlib import Path
import csv, json, os, threading
from flask import Flask, jsonify, request, send_from_directory

ROOT = Path(__file__).resolve().parent.parent
DASH = ROOT / "dashboard"
DATA = ROOT / "data"
CSV = DATA / "readings.csv"
EVENTS = DATA / "sensor_events.jsonl"
FIELDS = ["timestamp", "device", "ssid", "rssi", "channel"]
lock = threading.Lock()
app = Flask(__name__, static_folder=None)


def now():
    return datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds")


def ensure_data():
    DATA.mkdir(parents=True, exist_ok=True)
    if not CSV.exists():
        with CSV.open("w", newline="", encoding="utf-8") as f:
            csv.DictWriter(f, fieldnames=FIELDS).writeheader()
    EVENTS.touch(exist_ok=True)


def save_rows(rows):
    ensure_data()
    with lock, CSV.open("a", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS)
        writer.writerows([{k: row.get(k, "") for k in FIELDS} for row in rows])


def get_rows(limit=100):
    ensure_data()
    with lock, CSV.open(newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    return rows[-limit:][::-1]


def save_event(event):
    ensure_data()
    row = {"timestamp": now(), "device": str(event.get("device", "esp32"))[:64],
           "sensor": str(event.get("sensor", "unknown"))[:64],
           "event": str(event.get("event", "unknown"))[:64],
           "active": bool(event.get("active", False)),
           "distance_cm": event.get("distance_cm"),
           "confidence": event.get("confidence"),
           "metadata": event.get("metadata", {})}
    if row["distance_cm"] is not None:
        try: row["distance_cm"] = max(0, min(100000, float(row["distance_cm"])))
        except (TypeError, ValueError): row["distance_cm"] = None
    if row["confidence"] is not None:
        try: row["confidence"] = max(0, min(1, float(row["confidence"])))
        except (TypeError, ValueError): row["confidence"] = None
    if not isinstance(row["metadata"], dict): row["metadata"] = {}
    # Avoid storing arbitrarily large metadata payloads.
    row["metadata"] = json.loads(json.dumps(row["metadata"]))
    with lock, EVENTS.open("a", encoding="utf-8") as f:
        f.write(json.dumps(row, ensure_ascii=False) + "\n")
    return row


def get_events(limit=50):
    ensure_data()
    with lock, EVENTS.open(encoding="utf-8") as f:
        lines = f.readlines()[-limit:]
    out = []
    for line in reversed(lines):
        try: out.append(json.loads(line))
        except json.JSONDecodeError: continue
    return out


@app.get("/")
def index():
    return send_from_directory(DASH, "index.html")


@app.get("/<path:path>")
def assets(path):
    return send_from_directory(DASH, path)


@app.get("/api/health")
@app.get("/api/status")
def status():
    rows = get_rows(1)
    with CSV.open(encoding="utf-8") as f:
        total = max(0, sum(1 for _ in f) - 1)
    events = get_events(1)
    return jsonify(ok=True, service="RoomScanner", version="2.1.0", time=now(), total_saved=total,
                   latest=rows[0] if rows else None, latest_sensor_event=events[0] if events else None)


@app.get("/api/readings")
def readings():
    try: limit = max(1, min(500, int(request.args.get("limit", "100"))))
    except ValueError: return jsonify(ok=False, error="limit must be an integer"), 400
    return jsonify(ok=True, readings=get_rows(limit))


@app.post("/api/scan")
def scan():
    data = request.get_json(silent=True)
    if not isinstance(data, dict) or not isinstance(data.get("networks", []), list):
        return jsonify(ok=False, error="Expected JSON object with a networks list"), 400
    stamp, rows = now(), []
    for item in data.get("networks", [])[:100]:
        if not isinstance(item, dict): continue
        try: rssi, channel = int(item["rssi"]), int(item.get("channel", 0))
        except (KeyError, TypeError, ValueError): continue
        if -127 <= rssi <= 0:
            rows.append({"timestamp": stamp, "device": str(data.get("device", "esp32"))[:64],
                         "ssid": str(item.get("ssid", ""))[:128], "rssi": rssi, "channel": channel})
    if rows: save_rows(rows)
    return jsonify(ok=True, received_networks=len(rows), time=stamp)


@app.post("/api/sensor")
def sensor_event():
    """Common event endpoint for supported ESP32 sensor adapters."""
    data = request.get_json(silent=True)
    if not isinstance(data, dict): return jsonify(ok=False, error="Expected a JSON object"), 400
    if not data.get("sensor") or not data.get("event"):
        return jsonify(ok=False, error="sensor and event are required"), 400
    row = save_event(data)
    return jsonify(ok=True, received=True, event=row), 201


@app.get("/api/events")
def sensor_events():
    try: limit = max(1, min(200, int(request.args.get("limit", "50"))))
    except ValueError: return jsonify(ok=False, error="limit must be an integer"), 400
    return jsonify(ok=True, events=get_events(limit))


@app.post("/api/demo")
def demo():
    save_rows([{"timestamp": now(), "device": "demo", "ssid": "DEMO — no real scan", "rssi": -55, "channel": 0}])
    return jsonify(ok=True)


@app.post("/api/demo-event")
def demo_event():
    row = save_event({"device": "demo", "sensor": "demo", "event": "movement", "active": True,
                      "confidence": 0.8, "metadata": {"note": "synthetic demo event; not a real detection"}})
    return jsonify(ok=True, event=row)


if __name__ == "__main__":
    ensure_data()
    port = int(os.environ.get("PORT", "5000"))
    print(f"RoomScanner 2.1.0: http://127.0.0.1:{port}")
    print("Sensor event API: POST /api/sensor | Event history: GET /api/events")
    app.run(host="0.0.0.0", port=port, debug=False)
