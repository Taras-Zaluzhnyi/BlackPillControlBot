import os
import time
import dotenv
import serial
from serial_link import open_port, send_command, read_response, close_port

dotenv.load_dotenv(".env")
SERIAL_PORT = os.getenv("SERIAL_PORT")

try:
    ser = open_port(SERIAL_PORT)
except serial.SerialException as e:
    print(f"[ERROR] Could not open port: {e}. Check SERIAL_PORT in .env")
    exit(1)

time.sleep(2)  # Wait for STM32 reset after port open (DTR pulse)

for command in ["LED_ON", "LED_OFF", "STATUS"]:
    send_command(ser, command)
    response = read_response(ser)
    print(f"[{command}] -> {response if response is not None else 'NO_RESPONSE'}")

close_port(ser)