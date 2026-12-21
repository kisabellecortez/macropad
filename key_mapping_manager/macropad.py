import asyncio
from bleak import BleakScanner, BleakClient
import json
import webbrowser
import os
import pyautogui

SERVICE_UUID = "12345678-1234-1234-1234-123456789000"
CHARACTERISTIC_UUID = "12345678-1234-1234-1234-123456789001"

with open("key_mappings.json", "r", encoding="utf-8") as file:
    key_mappings = json.load(file)


async def main():
    print("Scanning for ESP32_Macropad...")

    device = await BleakScanner.find_device_by_name(
        "ESP32_Macropad",
        timeout=30
    )

    if device is None:
        print("ESP32_Macropad not found.")

    print(f"Found macropad: {device.address}")

    async with BleakClient(device) as client:
        if not client.is_connected:
            print("Failed to connect.")
            return

        print("Connected to ESP32_Macropad.")

        await client.start_notify(
            CHARACTERISTIC_UUID,
            notification_handler
        )

        print("Listening for macropad key presses...")

        while client.is_connected:
            await asyncio.sleep(1)

        print("Disconnected from macropad.")


def notification_handler(sender, data: bytearray):
    key_num = data.decode("utf-8").strip()

    print(f"Received key: {key_num}")

    execute_shortcut(key_num)


def execute_shortcut(key_num: str):
    if key_num == "VOL_UP":
        pyautogui.press("volumeup")
        print(f"Increased volume.")
        return 

    elif key_num == "VOL_DOWN":
        pyautogui.press("volumedown")
        print(f"Decreased volume.")
        return 

    elif key_num == "MEDIA_PLAY_PAUSE":
        pyautogui.press("playpause")
        return 
    
    key_config = key_mappings["keys"].get(key_num)

    if not key_config:
        print(f"Key {key_num} is not configured.")
        return

    type = key_config["type"]
    path = key_config["path"]

    try:
        if type == "website":
            webbrowser.open_new_tab(path)

        elif type == "application":
            os.startfile(path)

    except Exception as e:
        print(f"Failed to execute key {key_num}: {path}")


if __name__ == "__main__":
    try:
        asyncio.run(main())

    except KeyboardInterrupt:
        print("\nMacropad application stopped.")