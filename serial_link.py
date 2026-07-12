import asyncio
import serial

BAUD_RATE = 9600
READ_TIMEOUT = 1.0  # seconds

def open_port(port_name: str) -> serial.Serial:
    """Open serial port. Raises SerialException if port unavailable."""
    return serial.Serial(port = port_name, baudrate = BAUD_RATE, timeout = READ_TIMEOUT)

def send_command(ser: serial.Serial, command: str) -> None:
    if ser is None:
        raise ValueError("Serial port is not open")
    ser.write(command.encode('utf-8') + b'\r')

def read_response(ser: serial.Serial) -> str | None:
    if ser is None:
        raise ValueError("Serial port is not open")
    response = ser.readline()
    if response:
        return response.decode('utf-8', 'ignore').strip()
    return None

def close_port(ser: serial.Serial) -> None:
    ser.close()

async def async_send_command(ser: serial.Serial, command: str) -> None:
    loop = asyncio.get_running_loop()
    await loop.run_in_executor(None, send_command, ser, command)

async def async_read_response(ser: serial.Serial) -> str | None:
    loop = asyncio.get_running_loop()
    return await loop.run_in_executor(None, read_response, ser)