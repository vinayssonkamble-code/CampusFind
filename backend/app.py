
from flask import Flask, jsonify, request, send_from_directory
import subprocess
import os
from pathlib import Path

app = Flask(__name__)

PROJECT_DIR = Path(__file__).resolve().parent.parent
FRONTEND_DIR = PROJECT_DIR / "frontend"
DATA_DIR = PROJECT_DIR / "backend" / "c_engine" / "data"

DATA_FILE = DATA_DIR / "items.txt"
FOUND_DATA_FILE = DATA_DIR / "found_items.txt"
CLAIM_DATA_FILE = DATA_DIR / "claims.txt"
CLAIM_COUNTER_FILE = DATA_DIR / "claim_counter.txt"
HISTORY_DATA_FILE = DATA_DIR / "claim_history.txt"

C_PROGRAM = PROJECT_DIR / "backend" / "c_engine" / "campusfind"


# ----------------------------------
# RUN C PROGRAM
# WINDOWS: THROUGH WSL
# LINUX: DIRECTLY
# ----------------------------------

def run_c_engine(*arguments):
    if os.name == "nt":
        command = [
            "wsl.exe",
            "--exec",
            "/mnt/b/CampusFind/backend/c_engine/campusfind",
            *arguments
        ]

        return subprocess.run(
            command,
            capture_output=True,
            text=True,
            timeout=10
        )

    return subprocess.run(
        [str(C_PROGRAM), *arguments],
        cwd=PROJECT_DIR,
        capture_output=True,
        text=True,
        timeout=10
    )


# ----------------------------------
# READ ITEM FILES
# ----------------------------------

def read_items(file_path):
    items = []

    if file_path.exists():
        for line in file_path.read_text(encoding="utf-8").splitlines():
            parts = line.split("|")

            if len(parts) == 3:
                items.append({
                    "id": parts[0],
                    "name": parts[1],
                    "location": parts[2]
                })

    return items


# ----------------------------------
# GENERATE ITEM ID
# ----------------------------------

def generate_item_id(file_path, starting_id):
    max_id = starting_id - 1

    if file_path.exists():
        for line in file_path.read_text(encoding="utf-8").splitlines():
            parts = line.split("|", 1)

            if len(parts) == 2 and parts[0].isdigit():
                max_id = max(max_id, int(parts[0]))

    return max_id + 1


# ----------------------------------
# GENERATE CLAIM ID
# ----------------------------------

def generate_claim_id():
    if CLAIM_COUNTER_FILE.exists():
        content = CLAIM_COUNTER_FILE.read_text(
            encoding="utf-8"
        ).strip()

        if content.isdigit():
            return int(content)

    max_id = 300

    if CLAIM_DATA_FILE.exists():
        for line in CLAIM_DATA_FILE.read_text(
            encoding="utf-8"
        ).splitlines():
            parts = line.split("|")

            if parts and parts[0].isdigit():
                max_id = max(max_id, int(parts[0]))

    return max_id + 1


def save_next_claim_id(claim_id):
    DATA_DIR.mkdir(parents=True, exist_ok=True)

    CLAIM_COUNTER_FILE.write_text(
        str(claim_id + 1),
        encoding="utf-8"
    )


# ----------------------------------
# VALIDATE ITEM DETAILS
# ----------------------------------

def validate_item(data):
    if not data:
        return None, None, "No data received!"

    name = data.get("name", "")
    location = data.get("location", "")

    if not isinstance(name, str) or not isinstance(location, str):
        return None, None, "Invalid item details!"

    name = name.strip()
    location = location.strip()

    if not name or not location:
        return None, None, "Item name and location are required!"

    if len(name) > 90 or len(location) > 90:
        return None, None, "Maximum 90 characters allowed!"

    if (
        any(ord(char) < 32 for char in name + location)
        or "|" in name
        or "|" in location
    ):
        return None, None, "Please remove invalid characters!"

    return name, location, None


# ----------------------------------
# HOME
# ----------------------------------

@app.route("/")
def home():
    return send_from_directory(FRONTEND_DIR, "index.html")


# ==================================
# LOST ITEMS
# ==================================

@app.route("/api/lost-items", methods=["GET"])
def get_lost_items():
    try:
        result = run_c_engine()

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Could not retrieve lost items.",
                "error": result.stderr or result.stdout
            }), 500

        return jsonify({
            "success": True,
            "items": read_items(DATA_FILE),
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


@app.route("/api/lost-items", methods=["POST"])
def add_lost_item():
    try:
        data = request.get_json(silent=True)
        name, location, error = validate_item(data)

        if error:
            return jsonify({
                "success": False,
                "message": error
            }), 400

        DATA_DIR.mkdir(parents=True, exist_ok=True)
        item_id = generate_item_id(DATA_FILE, 101)

        result = run_c_engine("add", str(item_id), name, location)

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "C program could not save the item.",
                "error": result.stderr or result.stdout
            }), 500

        return jsonify({
            "success": True,
            "message": "Lost item reported successfully!",
            "item_id": item_id
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


# ==================================
# FOUND ITEMS
# ==================================

@app.route("/api/found-items", methods=["GET"])
def get_found_items():
    try:
        result = run_c_engine("list-found")

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Could not retrieve found items.",
                "error": result.stderr or result.stdout
            }), 500

        return jsonify({
            "success": True,
            "items": read_items(FOUND_DATA_FILE),
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


@app.route("/api/found-items", methods=["POST"])
def add_found_item():
    try:
        data = request.get_json(silent=True)
        name, location, error = validate_item(data)

        if error:
            return jsonify({
                "success": False,
                "message": error
            }), 400

        DATA_DIR.mkdir(parents=True, exist_ok=True)
        item_id = generate_item_id(FOUND_DATA_FILE, 201)

        result = run_c_engine(
            "add-found", str(item_id), name, location
        )

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "C program could not save the found item.",
                "error": result.stderr or result.stdout
            }), 500

        return jsonify({
            "success": True,
            "message": "Found item reported successfully!",
            "item_id": item_id
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


# ==================================
# SEARCH LOST ITEMS
# ==================================

@app.route("/api/search", methods=["GET"])
def search_lost_items():
    try:
        keyword = request.args.get("keyword", "").strip()

        if not keyword:
            return jsonify({
                "success": False,
                "message": "Please enter a search keyword."
            }), 400

        if len(keyword) >= 100 or any(ord(char) < 32 for char in keyword):
            return jsonify({
                "success": False,
                "message": "Invalid search keyword."
            }), 400

        result = run_c_engine("search", keyword)

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "C search could not be completed.",
                "error": result.stderr or result.stdout
            }), 500

        items = []
        current_item = {}

        for line in result.stdout.splitlines():
            line = line.strip()

            if line.startswith("ID:"):
                current_item = {
                    "id": line.replace("ID:", "", 1).strip()
                }

            elif line.startswith("Item:") and current_item:
                current_item["name"] = line.replace(
                    "Item:", "", 1
                ).strip()

            elif line.startswith("Location:") and current_item:
                current_item["location"] = line.replace(
                    "Location:", "", 1
                ).strip()

                if all(key in current_item for key in
                       ("id", "name", "location")):
                    items.append(current_item)

                current_item = {}

        return jsonify({
            "success": True,
            "keyword": keyword,
            "total_matches": len(items),
            "items": items,
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


# ==================================
# MATCH LOST AND FOUND ITEMS
# ==================================

@app.route("/api/matches", methods=["GET"])
def get_possible_matches():
    try:
        result = run_c_engine("match")

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Matching could not be completed.",
                "error": result.stderr or result.stdout
            }), 500

        matches = []
        current_match = {}

        for line in result.stdout.splitlines():
            line = line.strip()

            if line.startswith("POSSIBLE MATCH"):
                current_match = {}

            elif line.startswith("LOST_ID:"):
                current_match["lost_id"] = line.split(":", 1)[1].strip()

            elif line.startswith("LOST_ITEM:"):
                current_match["lost_item"] = line.split(":", 1)[1].strip()

            elif line.startswith("LOST_LOCATION:"):
                current_match["lost_location"] = line.split(":", 1)[1].strip()

            elif line.startswith("FOUND_ID:"):
                current_match["found_id"] = line.split(":", 1)[1].strip()

            elif line.startswith("FOUND_ITEM:"):
                current_match["found_item"] = line.split(":", 1)[1].strip()

            elif line.startswith("FOUND_LOCATION:"):
                current_match["found_location"] = line.split(":", 1)[1].strip()

            elif line.startswith("LOCATION_STATUS:"):
                current_match["location_status"] = line.split(":", 1)[1].strip()
                matches.append(current_match)
                current_match = {}

        return jsonify({
            "success": True,
            "total_matches": len(matches),
            "matches": matches,
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


# ==================================
# CLAIM MANAGEMENT - QUEUE
# ==================================

@app.route("/api/claims", methods=["GET"])
def get_claims():
    try:
        result = run_c_engine("list-claims")

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Could not retrieve pending claims.",
                "error": result.stderr or result.stdout
            }), 500

        claims = []
        current_claim = {}

        for line in result.stdout.splitlines():
            line = line.strip()

            if line.startswith("CLAIM_ID:"):
                current_claim = {
                    "claim_id": line.split(":", 1)[1].strip()
                }

            elif line.startswith("LOST_ITEM_ID:"):
                current_claim["lost_item_id"] = line.split(":", 1)[1].strip()

            elif line.startswith("STUDENT_NAME:"):
                current_claim["student_name"] = line.split(":", 1)[1].strip()
                claims.append(current_claim)
                current_claim = {}

        return jsonify({
            "success": True,
            "total_claims": len(claims),
            "claims": claims,
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


@app.route("/api/claims", methods=["POST"])
def add_claim():
    try:
        data = request.get_json(silent=True)

        if not data:
            return jsonify({
                "success": False,
                "message": "No data received!"
            }), 400

        lost_item_id = data.get("lost_item_id")
        student_name = data.get("student_name", "")

        if isinstance(lost_item_id, bool):
            return jsonify({
                "success": False,
                "message": "Invalid lost item ID."
            }), 400

        if not str(lost_item_id).isdigit():
            return jsonify({
                "success": False,
                "message": "Please provide a valid lost item ID."
            }), 400

        if not isinstance(student_name, str):
            return jsonify({
                "success": False,
                "message": "Invalid student name."
            }), 400

        student_name = student_name.strip()

        if not student_name:
            return jsonify({
                "success": False,
                "message": "Student name is required."
            }), 400

        if (
            len(student_name) > 90
            or "|" in student_name
            or any(ord(char) < 32 for char in student_name)
        ):
            return jsonify({
                "success": False,
                "message": "Invalid student name."
            }), 400

        DATA_DIR.mkdir(parents=True, exist_ok=True)

        claim_id = generate_claim_id()

        result = run_c_engine(
            "add-claim",
            str(claim_id),
            str(int(lost_item_id)),
            student_name
        )

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Could not submit the claim.",
                "error": result.stderr or result.stdout
            }), 400

        save_next_claim_id(claim_id)

        return jsonify({
            "success": True,
            "message": "Claim submitted successfully!",
            "claim_id": claim_id,
            "lost_item_id": int(lost_item_id),
            "student_name": student_name
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


@app.route("/api/claims/process", methods=["POST"])
def process_claim():
    try:
        result = run_c_engine("process-claim")

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Could not process the claim.",
                "error": result.stderr or result.stdout
            }), 500

        processed_claim = {}

        for line in result.stdout.splitlines():
            line = line.strip()

            if line.startswith("PROCESSED_CLAIM_ID:"):
                processed_claim["claim_id"] = line.split(":", 1)[1].strip()

            elif line.startswith("LOST_ITEM_ID:"):
                processed_claim["lost_item_id"] = line.split(":", 1)[1].strip()

            elif line.startswith("STUDENT_NAME:"):
                processed_claim["student_name"] = line.split(":", 1)[1].strip()

        if not processed_claim:
            return jsonify({
                "success": False,
                "message": "There are no pending claims to process.",
                "c_engine_output": result.stdout
            }), 400

        return jsonify({
            "success": True,
            "message": "Oldest claim processed successfully!",
            "processed_claim": processed_claim,
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


# ==================================
# CLAIM HISTORY - STACK
# ==================================

@app.route("/api/claim-history", methods=["GET"])
def get_claim_history():
    try:
        result = run_c_engine("list-history")

        if result.returncode != 0:
            return jsonify({
                "success": False,
                "message": "Could not retrieve claim history.",
                "error": result.stderr or result.stdout
            }), 500

        history = []
        current_claim = {}

        for line in result.stdout.splitlines():
            line = line.strip()

            if line.startswith("CLAIM_ID:"):
                current_claim = {
                    "claim_id": line.split(":", 1)[1].strip()
                }

            elif line.startswith("LOST_ITEM_ID:"):
                current_claim["lost_item_id"] = line.split(":", 1)[1].strip()

            elif line.startswith("STUDENT_NAME:"):
                current_claim["student_name"] = line.split(":", 1)[1].strip()
                history.append(current_claim)
                current_claim = {}

        return jsonify({
            "success": True,
            "total_history": len(history),
            "history": history,
            "c_engine_output": result.stdout
        })

    except Exception as error:
        return jsonify({
            "success": False,
            "message": str(error)
        }), 500


# ==================================
# START FLASK
# ==================================

if __name__ == "__main__":
    app.run(
        host="0.0.0.0",
        port=int(os.environ.get("PORT", 5000)),
        debug=False
    )
