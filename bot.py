import logging
import os
import dotenv 
from aiogram import Bot, Dispatcher
from aiogram.types import Message
from aiogram.filters import Command
import asyncio
import serial
from serial_link import async_read_response, async_send_command, open_port, close_port
import logger

logging.basicConfig(level=logging.INFO, format='%(asctime)s [%(levelname)s] %(message)s')
dotenv.load_dotenv(".env")
BOT_TOKEN = os.getenv("BOT_TOKEN")
SERIAL_PORT = os.getenv("SERIAL_PORT")

if BOT_TOKEN is None:
    raise ValueError("BOT_TOKEN not found. Check the .env file")
if SERIAL_PORT is None:
    logging.warning("SERIAL_PORT not set in .env. Serial commands will not work.")

bot = Bot(token=BOT_TOKEN)
dp = Dispatcher()

async def on_shutdown(ser: serial.Serial):
    if ser is not None and ser.is_open:
        close_port(ser)
    await bot.session.close()

@dp.message(Command("start"))
async def start_command(message: Message):
    await message.answer("Hello there! I`m BlackPillBot")

@dp.message(Command("help"))
async def help_command(message: Message):
    await message.answer("Here are the available commands:\n"
    "/start - Start the bot\n"
    "/help - Show this help message\n"
    "/status - Get the status of the LED\n"
    "/led_on - Turn the LED on\n"
    "/led_off - Turn the LED off\n")

async def execute_command(ser: serial.Serial, command: str, message: Message) -> None:
    if ser is None:
        await message.answer("Serial port unavailable")
        return
    await async_send_command(ser, command)
    response = await async_read_response(ser)
    logger.log_event(command, response if response is not None else "NO_RESPONSE")
    await message.answer(response if response is not None else "No response from device")

@dp.message(Command("led_on"))
async def led_on_command(message: Message, ser: serial.Serial):
    await execute_command(ser, "LED_ON", message)

@dp.message(Command("led_off"))
async def led_off_command(message: Message, ser: serial.Serial):
    await execute_command(ser, "LED_OFF", message)

@dp.message(Command("status"))
async def status_command(message: Message, ser: serial.Serial):
    await execute_command(ser, "STATUS", message)

async def main():
    dp.shutdown.register(on_shutdown)
    try:
        ser = open_port(SERIAL_PORT)
    except serial.SerialException as e:
        logging.warning(f"Serial port unavailable: {e}. LED commands will not work.")
        ser = None
    
    dp["ser"] = ser
    await dp.start_polling(bot)

if __name__ == "__main__":
    asyncio.run(main())