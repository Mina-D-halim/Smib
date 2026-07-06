import json
import re
from dataclasses import dataclass
from pathlib import Path

from config import FACES_DIR, PEOPLE_FILE, ensure_directories


@dataclass(frozen=True)
class Person:
    id: int
    name: str
    slug: str


def slugify(name: str) -> str:
    slug = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")
    return slug or "person"


def load_people() -> list[Person]:
    ensure_directories()
    raw_people = json.loads(PEOPLE_FILE.read_text(encoding="utf-8"))
    return [Person(**item) for item in raw_people]


def save_people(people: list[Person]) -> None:
    payload = [person.__dict__ for person in people]
    PEOPLE_FILE.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


def get_or_create_person(name: str) -> Person:
    people = load_people()
    normalized = name.strip()
    if not normalized:
        raise ValueError("Name cannot be empty.")

    for person in people:
        if person.name.lower() == normalized.lower():
            return person

    base_slug = slugify(normalized)
    existing_slugs = {person.slug for person in people}
    slug = base_slug
    index = 2
    while slug in existing_slugs:
        slug = f"{base_slug}-{index}"
        index += 1

    next_id = max((person.id for person in people), default=0) + 1
    person = Person(id=next_id, name=normalized, slug=slug)
    people.append(person)
    save_people(people)
    person_face_dir(person).mkdir(parents=True, exist_ok=True)
    return person


def person_face_dir(person: Person) -> Path:
    return FACES_DIR / f"{person.id:04d}-{person.slug}"


def find_person_by_id(person_id: int) -> Person | None:
    for person in load_people():
        if person.id == person_id:
            return person
    return None
