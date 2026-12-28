import csv
import ctypes
import os
import shutil
import subprocess
import sys
import tkinter as tk
import zipfile
from collections import defaultdict
from datetime import datetime
from tkinter import filedialog
import re


try:
    ctypes.windll.shcore.SetProcessDpiAwareness(1)
except AttributeError:
    pass


# Simulator se nalazi u istom folderu kao i ova Python skripta.
EXE_PATH = os.path.normpath(
    os.path.join(os.path.dirname(__file__), "simulacija.exe")
)


# Zadaci koji se stvarno evaluiraju.
VALID_TASKS = {1, 2, 3, 4, 6, 7, 11, 12, 13}


# Nazivi flagova za svaki zadatak.
FLAG_NAMES = {
    1: [
        "did everything in simulation",
        "one sequence only",
        "when pressed block",
        "port C in event block",
        "pressed option in event block",
        "motor block",
        "motor A in motor block",
        "motor rotation 1 in motor block",
        "motor direction in motor block"
    ],
    2: [
        "moved a bit",
        "correct distance",
        "correct direction",
        "event block"
    ],
    3: [
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "event block"
    ],
    4: [
        "did everything in simulation",
        "one sequence only",
        "when pressed block",
        "port C in event block",
        "pressed option in event block",
        "motor block open",
        "motor B in motor block",
        "direction",
        "unit",
        "wait block",
        "wait duration",
        "motor block close",
        "motor B in motor block",
        "direction",
        "unit"
    ],
    6: [
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "opened",
        "closed",
        "waited",
        "correct order",
        "event block"
    ],
    7: [
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "opened",
        "closed",
        "waited",
        "correct order",
        "event block"
    ],
    11: [
        "did everything in simulation",
        "one sequence only",
        "when color event",
        "D sensor",
        "yellow color",
        "wait before block",
        "wait before duration",
        "drive block",
        "motor A in drive block",
        "direction in drive block",
        "unit in drive block",
        "open block",
        "motor B in open block",
        "direction in open block",
        "unit in open block",
        "wait basket block",
        "wait basket duration",
        "close block",
        "motor B in close block",
        "direction in close block",
        "unit in close block",
        "return block",
        "motor A in return block",
        "direction in return block",
        "unit in return block"
    ],
    12: [
        "started moving only after color",
        "waited before moving",
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "opened",
        "closed",
        "waited",
        "correct order",
        "event block"
    ],
    13: [
        "started moving only after color pink",
        "waited before moving pink",
        "moved a bit pink",
        "changed direction pink",
        "correct distance 1 pink",
        "correct distance 2 pink",
        "correct direction 1 pink",
        "correct direction 2 pink",
        "opened pink",
        "closed pink",
        "waited pink",
        "correct order pink",

        "started moving only after color blue",
        "waited before moving blue",
        "moved a bit blue",
        "changed direction blue",
        "correct distance 1 blue",
        "correct distance 2 blue",
        "correct direction 1 blue",
        "correct direction 2 blue",
        "opened blue",
        "closed blue",
        "waited blue",
        "correct order blue",

        "started moving only after color yellow",
        "waited before moving yellow",
        "moved a bit yellow",
        "changed direction yellow",
        "correct distance 1 yellow",
        "correct distance 2 yellow",
        "correct direction 1 yellow",
        "correct direction 2 yellow",
        "opened yellow",
        "closed yellow",
        "waited yellow",
        "correct order yellow"
    ],
}


TIMESTAMP_FORMAT = "%Y-%m-%d-%H-%M-%S,%f"

def log_unexpected_error(log_path, student_folder, task, file_name, error):
    with open(log_path, "a", encoding="utf-8") as error_file:
        error_file.write(
            f"Student folder: {student_folder}\n"
            f"Task: {task}\n"
            f"File: {file_name}\n"
            f"Error: {error}\n"
            f"{'-' * 80}\n"
        )

def log_unexpected_stderr(stderr, error_log_path, student_folder, task, file_name):
    """
    Zapisuje neočekivane greške iz stderr-a.
    Nepoznati opcode se namjerno ignorira.
    """
    if not stderr:
        return

    unexpected_lines = []

    for line in stderr.splitlines():
        stripped_line = line.strip()

        if not stripped_line:
            continue

        # Nepoznati blok za sada namjerno ignoriramo.
        is_unknown_block = (
            "[BLOCK ERROR]" in stripped_line
            and (
                "bad_function_call" in stripped_line
                or "Bad function call for opcode" in stripped_line
            )
        )

        if is_unknown_block:
            continue

        unexpected_lines.append(stripped_line)

    if unexpected_lines:
        log_unexpected_error(
            error_log_path,
            student_folder,
            task,
            file_name,
            "Neočekivani STDERR:\n"
            + "\n".join(unexpected_lines),
        )


def extract_sb3(file_dir, file_name, output_dir):
    """
    Ekstraktira ZIP/.sb3/.llsp3 datoteku u output_dir.
    """
    file_path = os.path.join(file_dir, file_name)

    with zipfile.ZipFile(file_path, "r") as zip_ref:
        zip_ref.extractall(output_dir)


def clean_dir(path):
    """
    Briše sadržaj foldera, ali ostavlja sam folder.
    """
    os.makedirs(path, exist_ok=True)

    for name in os.listdir(path):
        full_path = os.path.join(path, name)

        if os.path.isfile(full_path) or os.path.islink(full_path):
            os.remove(full_path)
        elif os.path.isdir(full_path):
            shutil.rmtree(full_path)


def get_all_snapshots(snapshots_dir):
    """
    Učitava sve .llsp3 snapshotove iz foldera.

    Očekivani oblik imena datoteke je npr:

        175335889894454070 Project 4.llsp3

    Prvi dio imena koristi se kao Unix timestamp u mikrosekundama.
    """
    if not os.path.isdir(snapshots_dir):
        return {}

    snapshot_files = [
        file_name
        for file_name in os.listdir(snapshots_dir)
        if file_name.lower().endswith((".llsp3", ".llsp"))
    ]

    timestamp_to_file = {}

    for file_name in snapshot_files:
        timestamp_string = file_name.split(" ")[0]

        try:
            unix_timestamp = float(
                timestamp_string[:10] + "." + timestamp_string[10:]
            )
            timestamp = datetime.fromtimestamp(unix_timestamp)
            timestamp_to_file[timestamp] = file_name
        except (ValueError, OverflowError):
            print(
                f"    Preskačem snapshot '{file_name}': "
                "neispravan timestamp."
            )

    return timestamp_to_file


def parse_log_file(log_path):
    """
    Parsira metadata log i vraća periode za svaki zadatak.

    Povratna vrijednost:

        {
            1: [
                ("2025-12-01-10-35-10,3", "2025-12-01-10-38-09,7"),
                ...
            ],
            2: [
                ...
            ]
        }

    Svaki Task zapis predstavlja početak novog trenutnog zadatka.
    Prethodni zadatak završava u trenutku novog Task zapisa.
    """
    if not os.path.isfile(log_path):
        return {}

    with open(log_path, "r", encoding="utf-8") as metadata_file:
        lines = [
            line.strip()
            for line in metadata_file
            if line.strip()
        ]

    task_events = []

    for line in lines:
        if "Task:" not in line:
            continue

        parts = line.split()

        # Očekivani format:
        #
        # timestamp Task: task_id action Time_spent_on_previous_task: ...
        #
        # Primjer:
        #
        # 2025-12-01-10-29-42,1 Task: 0 Next ...
        if len(parts) < 3:
            print(f"    Preskačem neispravan metadata zapis: {line}")
            continue


        try:
            task_id = int(parts[2]) + 1
            timestamp = datetime.strptime(parts[0], TIMESTAMP_FORMAT)
        except (ValueError, IndexError):
            print(f"    Preskačem neispravan metadata zapis: {line}")
            continue

        task_events.append((timestamp, task_id))

    return sorted(task_events, key=lambda event: event[0])


def get_task_state(task_events, snapshot_time):
    """
    Za trenutak snapshota vraća:

        (trenutno otvoreni zadatak, zadaci po kojima treba ocijeniti)

    Ocjenjuje se po svim valjanim zadacima otvorenima do tog trenutka.
    """
    open_task = None
    opened_tasks = set()

    for event_time, task_id in task_events:
        if event_time > snapshot_time:
            break

        open_task = task_id
        opened_tasks.add(task_id)

    return open_task, sorted(opened_tasks & VALID_TASKS)



def parse_simulation_output(stdout_text):
    """
    Parsira izlaz simulatora.

    Očekivani format:

        score
        true
        false
        true
        ...

    Vraća:

        (score, flags)
    """
    lines = stdout_text.strip().splitlines()

    if not lines:
        return -1, []

    try:
        score = int(lines[0].strip())
    except ValueError:
        return -1, []

    flags = []

    for line in lines[1:]:
        value = line.strip().lower()

        if value == "true":
            flags.append(True)
        elif value == "false":
            flags.append(False)

    return score, flags



def extract_snapshot(
    snapshots_dir,
    file_name,
    output_dir,
    error_log_path,
    student_folder,
):
    """
    Raspakirava jedan snapshot i vraća putanju do project.json,
    ili None ako to ne uspije.
    """
    clean_dir(output_dir)

    try:
        # Snapshot je .llsp3 ZIP arhiva.
        extract_sb3(snapshots_dir, file_name, output_dir)

        # Iz snapshot projekta izvlači se scratch.sb3.
        extract_sb3(output_dir, "scratch.sb3", output_dir)
    except (OSError, zipfile.BadZipFile, KeyError) as error:
        log_unexpected_error(
            error_log_path,
            student_folder,
            "svi",
            file_name,
            f"Greška pri raspakiravanju: {error}",
        )
        return None

    json_file_path = os.path.join(output_dir, "project.json")

    if not os.path.isfile(json_file_path):
        log_unexpected_error(
            error_log_path,
            student_folder,
            "svi",
            file_name,
            "Nije pronađen project.json.",
        )
        return None

    return json_file_path


def run_simulation(
    task,
    json_file_path,
    file_name,
    error_log_path,
    student_folder,
):
    """
    Pokreće simulator za jedan zadatak nad jednim snapshotom.
    Vraća (score, flags), ili None ako je došlo do greške.
    """
    try:
        result = subprocess.run(
            [
                EXE_PATH,
                str(task),
                json_file_path,
            ],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            cwd=os.path.dirname(EXE_PATH),
            env={
                **os.environ,
                "PATH": (
                    os.path.dirname(EXE_PATH)
                    + ";"
                    + os.environ.get("PATH", "")
                ),
            },
            timeout=30,
            check=False,
        )
    except subprocess.TimeoutExpired:
        error = "Simulator timeout nakon 30 sekundi."

        log_unexpected_error(
            error_log_path,
            student_folder,
            task,
            file_name,
            error,
        )
        return None
    except OSError as error:
        log_unexpected_error(
            error_log_path,
            student_folder,
            task,
            file_name,
            error,
        )
        return None

    stderr = result.stderr.strip()

    # Provjerava stderr bez obzira na return code.
    # Ovo hvata i greške koje simulator interno uhvati,
    # ali ipak završi s returncode == 0.
    log_unexpected_stderr(
        stderr=stderr,
        error_log_path=error_log_path,
        student_folder=student_folder,
        task=task,
        file_name=file_name,
    )

    if result.returncode != 0:
        log_unexpected_error(
            error_log_path,
            student_folder,
            task,
            file_name,
            (
                f"Return code: {result.returncode}\n"
                f"STDERR:\n{stderr}\n"
                f"STDOUT:\n{result.stdout}"
            ),
        )
        return None

    score, flags = parse_simulation_output(result.stdout)

    if score < 0:
        log_unexpected_error(
            error_log_path,
            student_folder,
            task,
            file_name,
            (
                f"Neispravan izlaz simulatora.\n"
                f"STDOUT:\n{result.stdout}\n"
                f"STDERR:\n{result.stderr}"
            ),
        )

        print(
            f"        Simulator je vratio neispravan izlaz "
            f"za '{file_name}'."
        )
        return None

    return score, flags


def format_flags(flags):
    """
    [True, False, True] -> "1, 3"
    Brojevi odgovaraju redoslijedu u FLAG_NAMES.
    """
    fulfilled = [
        str(number)
        for number, value in enumerate(flags, start=1)
        if value
    ]

    return ", ".join(fulfilled) if fulfilled else "nijedan"


def evaluate_snapshots(
    all_snapshots,
    task_events,
    snapshots_dir,
    output_dir,
    error_log_path,
    student_folder,
    correct_solutions_root
):
    """
    Svaki snapshot ocjenjuje po svim zadacima otvorenima do trenutka
    kad je napravljen. Vraća retke ispisa za jednog pristupnika.
    """
    report_lines = []
    snapshots = sorted(all_snapshots.items())

    for number, (timestamp, file_name) in enumerate(snapshots, start=1):
        open_task, tasks = get_task_state(task_events, timestamp)
        time_text = timestamp.strftime("%Y-%m-%d %H:%M:%S")
        prefix = f"snapshot {number}"

        if open_task is None:
            report_lines.append(
                f"{prefix}: nije ocijenjen (prije prvog Task zapisa) | "
                f"timestamp snapshota: {time_text}"
            )
            report_lines.append("")
            continue

        suffix = (
            f"otvoren zad. {open_task} trenutno | "
            f"timestamp snapshota: {time_text}"
        )

        print(
            f"  snapshot {number}/{len(snapshots)}: "
            f"otvoren zad. {open_task}, ocjenjujem po {tasks}"
        )

        if not tasks:
            report_lines.append(
                f"{prefix}: nema zadataka za ocjenjivanje | {suffix}"
            )
            report_lines.append("")
            continue

        # Raspakirava se jednom, a simulator se pokreće za svaki zadatak.
        json_file_path = extract_snapshot(
            snapshots_dir,
            file_name,
            output_dir,
            error_log_path,
            student_folder,
        )

        for task in tasks:
            result = None

            if json_file_path is not None:
                result = run_simulation(
                    task,
                    json_file_path,
                    file_name,
                    error_log_path,
                    student_folder,
                )

            if result is None:
                outcome = "GREŠKA (vidi neocekivane_greske.txt)"
            else:
                score, flags = result
                outcome = (
                    f"checkboxovi ispunjeni: {format_flags(flags)} | "
                    f"score: {score}"
                )
                save_correct_snapshot(
                    snapshots_dir=snapshots_dir,
                    file_name=file_name,
                    student_name=os.path.basename(os.path.normpath(student_folder)),
                    task=task,
                    flags=flags,
                    output_root=correct_solutions_root,
                )

            report_lines.append(
                f"{prefix}: zadatak {task}: {outcome} | {suffix}"
            )

        report_lines.append("")

    return report_lines

def write_report(report_lines, output_path, student_name, mode):
    """
    mode="w" stvara datoteku pristupnika, mode="a" dodaje u zajedničku.
    """
    separator = "=" * 40

    with open(output_path, mode, encoding="utf-8") as results_file:
        results_file.write(f"ispitanik: {student_name}\n")
        results_file.write(f"{separator}\n")

        for line in report_lines:
            results_file.write(f"{line}\n")

        results_file.write(f"{separator}\n")


def find_metadata_file(workshop_folder):
    """
    Pronalazi metadata datoteku.

    Primarno se koristi zadatci_metadata_clean.txt, a ako ona
    ne postoji, pokušava se zadatci_metadata.txt.
    """
    possible_names = [
        "zadatci_metadata_clean.txt",
        "zadatci_metadata.txt",
    ]

    for file_name in possible_names:
        metadata_path = os.path.join(
            workshop_folder,
            file_name,
        )

        if os.path.isfile(metadata_path):
            return metadata_path

    return None


def process_student(student_folder, error_log_path, combined_results_path, correct_solutions_root):
    """
    Obrađuje jednog pristupnika.
    """
    student_name = os.path.basename(
        os.path.normpath(student_folder)
    )

    workshop_folder = os.path.join(
        student_folder,
        "LEGO_workshop",
    )

    snapshots_dir = os.path.join(
        workshop_folder,
        "Lego Spike",
    )

    output_dir = os.path.join(
        workshop_folder,
        "extraction_folder",
    )

    csv_path = os.path.join(
        student_folder,
        "rezultati2.csv",
    )

    print()
    print("=" * 80)
    print(f"OBRAĐUJEM PRISTUPNIKA: {student_name}")
    print("=" * 80)

    if not os.path.isdir(workshop_folder):
        print(
            f"  Preskačem '{student_name}': "
            "ne postoji LEGO_workshop folder."
        )
        return False

    if not os.path.isdir(snapshots_dir):
        print(
            f"  Preskačem '{student_name}': "
            f"ne postoji folder '{snapshots_dir}'."
        )
        return False

    metadata_path = find_metadata_file(workshop_folder)

    if metadata_path is None:
        print(
            f"  Preskačem '{student_name}': "
            "nije pronađen metadata file."
        )
        return False

    if not os.path.isfile(EXE_PATH):
        print(
            f"  Greška: simulator ne postoji: {EXE_PATH}"
        )
        return False

    print(f"  Metadata: {metadata_path}")
    print(f"  Snapshoti: {snapshots_dir}")

    all_snapshots = get_all_snapshots(snapshots_dir)

    if not all_snapshots:
        print(
            f"  Preskačem '{student_name}': "
            "nema valjanih snapshotova."
        )
        return False

    task_events = parse_log_file(metadata_path)

    if not task_events:
        print(
            f"  Preskačem '{student_name}': "
            "metadata ne sadrži valjane task zapise."
        )
        return False

    report_lines = evaluate_snapshots(
        all_snapshots=all_snapshots,
        task_events=task_events,
        snapshots_dir=snapshots_dir,
        output_dir=output_dir,
        error_log_path=error_log_path,
        student_folder=student_folder,
        correct_solutions_root=correct_solutions_root
    )

    write_report(report_lines, csv_path, student_name, "w")
    write_report(report_lines, combined_results_path, student_name, "a")

    print()
    print(f"  CSV je spremljen u: {csv_path}")

    return True


def find_student_folders(root_folder):
    """
    Vraća podfoldere glavnog foldera.

    Svaki direktni podfolder tretira se kao folder jednog
    pristupnika. Sama provjera LEGO_workshop foldera radi se
    u process_student().
    """
    student_folders = []

    try:
        entries = os.scandir(root_folder)
    except OSError as error:
        print(
            f"Greška pri čitanju glavnog foldera: {error}"
        )
        return student_folders

    with entries:
        for entry in entries:
            if entry.is_dir():
                student_folders.append(entry.path)

    return sorted(
        student_folders,
        key=lambda path: os.path.basename(path).lower(),
    )


def save_correct_snapshot(
    snapshots_dir,
    file_name,
    student_name,
    task,
    flags,
    output_root,
):
    """
    Ako su svi flagovi za zadatak True (i lista nije prazna),
    kopira .llsp3 snapshot u <output_root>/task<task>/.
    """
    if not flags or not all(flags):
        return False

    task_dir = os.path.join(output_root, f"task{task}")
    os.makedirs(task_dir, exist_ok=True)

    safe_student = re.sub(r'[\\/:*?"<>|]+', "_", student_name)
    dest_name = f"{safe_student}_{file_name}"
    dest_path = os.path.join(task_dir, dest_name)

    shutil.copy2(os.path.join(snapshots_dir, file_name), dest_path)
    return True

def main():
    root = tk.Tk()
    root.withdraw()

    root_folder = filedialog.askdirectory(
        title=(
            "Odaberi glavni folder koji sadrži "
            "foldere pristupnika"
        )
    )

    root.destroy()

    if not root_folder:
        print("Nije odabran folder.")
        return

    if not os.path.isdir(root_folder):
        print(
            f"Odabrani folder ne postoji: {root_folder}"
        )
        return

    student_folders = find_student_folders(root_folder)

    error_log_path = os.path.join(
        root_folder,
        "neocekivane_greske2.txt",
    )

    combined_results_path = os.path.join(
        root_folder,
        "svi_rezultati2.csv",
    )

    correct_solutions_root = os.path.join(root_folder, "tocna_rjesenja")
    os.makedirs(correct_solutions_root, exist_ok=True)

    # Prethodni log se briše na početku novog pokretanja.
    with open(error_log_path, "w", encoding="utf-8") as error_file:
        error_file.write("")

    with open(combined_results_path, "w", encoding="utf-8") as combined_file:
        combined_file.write("")

    if not student_folders:
        print(
            "U odabranom folderu nisu pronađeni "
            "podfolderi pristupnika."
        )
        return

    processed_count = 0
    skipped_count = 0

    for student_folder in student_folders:
        was_processed = process_student(student_folder, error_log_path=error_log_path, combined_results_path=combined_results_path, correct_solutions_root=correct_solutions_root)

        if was_processed:
            processed_count += 1
        else:
            skipped_count += 1

    print()
    print("=" * 80)
    print("OBRADA ZAVRŠENA")
    print("=" * 80)
    print(f"Uspješno obrađeno: {processed_count}")
    print(f"Preskočeno: {skipped_count}")


if __name__ == "__main__":
    main()