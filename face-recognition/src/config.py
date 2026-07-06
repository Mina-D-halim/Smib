from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = PROJECT_ROOT / "data"
FACES_DIR = DATA_DIR / "faces"
MODELS_DIR = DATA_DIR / "models"
ATTENDANCE_DIR = DATA_DIR / "attendance"
PEOPLE_FILE = DATA_DIR / "people.json"
MODEL_FILE = MODELS_DIR / "lbph_model.yml"

DEFAULT_CAMERA_INDEX = 0
DEFAULT_SAMPLES = 50
DEFAULT_THRESHOLD = 70.0
FRAME_WIDTH = 900


def ensure_directories() -> None:
    for directory in (DATA_DIR, FACES_DIR, MODELS_DIR, ATTENDANCE_DIR):
        directory.mkdir(parents=True, exist_ok=True)
    if not PEOPLE_FILE.exists():
        PEOPLE_FILE.write_text("[]\n", encoding="utf-8")
