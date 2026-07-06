import argparse
from pathlib import Path

import cv2
import numpy as np

from attendance import AttendanceLog
from config import (
    DEFAULT_CAMERA_INDEX,
    DEFAULT_SAMPLES,
    DEFAULT_THRESHOLD,
    FRAME_WIDTH,
    ensure_directories,
)
from dataset import find_person_by_id, get_or_create_person, load_people, person_face_dir
from recognizer import create_face_detector, create_recognizer, detect_faces, load_model, save_model


def resize_frame(frame: np.ndarray, width: int = FRAME_WIDTH) -> np.ndarray:
    height, current_width = frame.shape[:2]
    if current_width <= width:
        return frame
    ratio = width / current_width
    return cv2.resize(frame, (width, int(height * ratio)))


def open_camera(camera_index: int) -> cv2.VideoCapture:
    camera = cv2.VideoCapture(camera_index)
    if not camera.isOpened():
        raise RuntimeError(f"Could not open camera index {camera_index}.")
    return camera


def register_person(args: argparse.Namespace) -> None:
    ensure_directories()
    person = get_or_create_person(args.name)
    output_dir = person_face_dir(person)
    output_dir.mkdir(parents=True, exist_ok=True)

    detector = create_face_detector()
    camera = open_camera(args.camera)
    saved = 0

    print("Press q to stop capturing early.")
    try:
        while saved < args.samples:
            ok, frame = camera.read()
            if not ok:
                raise RuntimeError("Camera frame could not be read.")

            frame = resize_frame(frame)
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            faces = detect_faces(gray, detector)

            for x, y, w, h in faces[:1]:
                face = cv2.resize(gray[y : y + h, x : x + w], (200, 200))
                file_path = output_dir / f"{saved + 1:04d}.png"
                cv2.imwrite(str(file_path), face)
                saved += 1
                cv2.rectangle(frame, (x, y), (x + w, y + h), (36, 180, 96), 2)
                cv2.putText(
                    frame,
                    f"Saved {saved}/{args.samples}",
                    (x, max(30, y - 10)),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.8,
                    (36, 180, 96),
                    2,
                )
                break

            cv2.imshow("Register Face", frame)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
    finally:
        camera.release()
        cv2.destroyAllWindows()

    print(f"Saved {saved} samples for {person.name} in {output_dir}")


def train_model(_: argparse.Namespace) -> None:
    ensure_directories()
    people = load_people()
    images: list[np.ndarray] = []
    labels: list[int] = []

    for person in people:
        folder = person_face_dir(person)
        for image_path in sorted(folder.glob("*.png")):
            image = cv2.imread(str(image_path), cv2.IMREAD_GRAYSCALE)
            if image is None:
                continue
            images.append(image)
            labels.append(person.id)

    if not images:
        raise RuntimeError("No training images found. Register at least one person first.")

    recognizer = create_recognizer()
    recognizer.train(images, np.array(labels, dtype=np.int32))
    save_model(recognizer)
    print(f"Trained model with {len(images)} images for {len(set(labels))} people.")


def recognize_faces(args: argparse.Namespace) -> None:
    ensure_directories()
    detector = create_face_detector()
    recognizer = load_model()
    attendance = AttendanceLog()
    camera = open_camera(args.camera)

    print("Press q to quit.")
    try:
        while True:
            ok, frame = camera.read()
            if not ok:
                raise RuntimeError("Camera frame could not be read.")

            frame = resize_frame(frame)
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            faces = detect_faces(gray, detector)

            for x, y, w, h in faces:
                face = cv2.resize(gray[y : y + h, x : x + w], (200, 200))
                label, confidence = recognizer.predict(face)
                person = find_person_by_id(label)

                if person is not None and confidence <= args.threshold:
                    name = person.name
                    color = (36, 180, 96)
                    attendance.mark_once(person)
                else:
                    name = "Unknown"
                    color = (40, 40, 230)

                cv2.rectangle(frame, (x, y), (x + w, y + h), color, 2)
                cv2.putText(
                    frame,
                    f"{name} ({confidence:.1f})",
                    (x, max(30, y - 10)),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.75,
                    color,
                    2,
                )

            cv2.imshow("Face Recognition", frame)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
    finally:
        camera.release()
        cv2.destroyAllWindows()


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Face recognition attendance project")
    subparsers = parser.add_subparsers(dest="command", required=True)

    register_parser = subparsers.add_parser("register", help="Capture face samples")
    register_parser.add_argument("--name", required=True, help="Person name")
    register_parser.add_argument("--samples", type=int, default=DEFAULT_SAMPLES)
    register_parser.add_argument("--camera", type=int, default=DEFAULT_CAMERA_INDEX)
    register_parser.set_defaults(func=register_person)

    train_parser = subparsers.add_parser("train", help="Train the recognizer")
    train_parser.set_defaults(func=train_model)

    recognize_parser = subparsers.add_parser("recognize", help="Recognize faces from webcam")
    recognize_parser.add_argument("--camera", type=int, default=DEFAULT_CAMERA_INDEX)
    recognize_parser.add_argument("--threshold", type=float, default=DEFAULT_THRESHOLD)
    recognize_parser.set_defaults(func=recognize_faces)

    return parser


def main() -> None:
    parser = build_parser()
    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
