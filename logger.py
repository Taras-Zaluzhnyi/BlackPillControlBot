import csv
from datetime import datetime
import os

LOG_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "log.csv")

def log_event(command: str, response: str) -> None:
    file_exists = os.path.exists(LOG_FILE)
    with open (LOG_FILE, 'a', newline='') as file:
        writer = csv.writer(file)
        if not file_exists:
            writer.writerow(["Timestamp", "Command", "Response"])
        writer.writerow([datetime.now().isoformat(), command, response])

    