from pathlib import Path

import cv2
import numpy as np

from config import MODEL_FILE


def create_face_detector() -> cv2.CascadeClassifier:
    cascade_path = Path(cv2.data.haarcascades) / "haarcascade_frontalface_default.xml"
    detector = cv2.CascadeClassifier(str(cascade_path))
    if detector.empty():
        raise RuntimeError(f"Could not load Haar cascade from {cascade_path}")
    return detector


def create_recognizer() -> cv2.face.LBPHFaceRecognizer:
    if not hasattr(cv2, "face"):
        raise RuntimeError(
            "cv2.face is unavailable. Install opencv-contrib-python, not opencv-python."
        )
    return cv2.face.LBPHFaceRecognizer_create()


def detect_faces(gray_frame: np.ndarray, detector: cv2.CascadeClassifier) -> list[tuple[int, int, int, int]]:
    faces = detector.detectMultiScale(
        gray_frame,
        scaleFactor=1.2,
        minNeighbors=5,
        minSize=(80, 80),
    )
    return list(faces)


def save_model(recognizer: cv2.face.LBPHFaceRecognizer) -> None:
    MODEL_FILE.parent.mkdir(parents=True, exist_ok=True)
    recognizer.write(str(MODEL_FILE))


def load_model() -> cv2.face.LBPHFaceRecognizer:
    if not MODEL_FILE.exists():
        raise FileNotFoundError("No trained model found. Run: python src\\app.py train")
    recognizer = create_recognizer()
    recognizer.read(str(MODEL_FILE))
    return recognizer
