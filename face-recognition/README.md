# Face Recognition Attendance Project

A simple Python/OpenCV face-recognition project for registering people,
training a recognizer, and marking attendance from a webcam.

## Features

- Capture training images from a webcam.
- Train an LBPH face recognizer.
- Recognize faces live from a webcam.
- Save attendance events to CSV.
- Keep known people metadata in JSON.

## Project Structure

```text
face-recognition/
  requirements.txt
  src/
    app.py
    attendance.py
    config.py
    dataset.py
    recognizer.py
  data/
    people.json
    faces/
    models/
    attendance/
```

## Setup

```powershell
cd "C:\Users\User\OneDrive\Documents\New project\face-recognition"
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

`opencv-contrib-python` is required because the LBPH recognizer lives in
OpenCV's contrib package.

## Usage

Register a new person:

```powershell
python src\app.py register --name "Alice"
```

Train the model after registering people:

```powershell
python src\app.py train
```

Start live recognition:

```powershell
python src\app.py recognize
```

Optional recognition threshold:

```powershell
python src\app.py recognize --threshold 65
```

Lower thresholds are stricter. If known people are being missed, raise the
threshold gradually. If strangers are being misidentified, lower it.

## Notes

- Use good lighting and capture each person from a few angles.
- Register at least 30-50 samples per person.
- This project is suitable for demos and controlled environments, not for
high-security identity verification.
