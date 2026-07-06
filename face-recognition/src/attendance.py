import csv
from datetime import datetime

from config import ATTENDANCE_DIR, ensure_directories
from dataset import Person


class AttendanceLog:
    def __init__(self) -> None:
        ensure_directories()
        today = datetime.now().strftime("%Y-%m-%d")
        self.path = ATTENDANCE_DIR / f"{today}.csv"
        self.seen_ids: set[int] = set()
        self._ensure_header()

    def _ensure_header(self) -> None:
        if self.path.exists():
            return
        with self.path.open("w", newline="", encoding="utf-8") as handle:
            writer = csv.writer(handle)
            writer.writerow(["person_id", "name", "timestamp"])

    def mark_once(self, person: Person) -> bool:
        if person.id in self.seen_ids:
            return False

        self.seen_ids.add(person.id)
        timestamp = datetime.now().isoformat(timespec="seconds")
        with self.path.open("a", newline="", encoding="utf-8") as handle:
            writer = csv.writer(handle)
            writer.writerow([person.id, person.name, timestamp])
        return True
