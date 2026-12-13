import os
import requests
from PIL import Image
import io

OUTPUT_DIR = r"C:\Users\dell\Desktop\rover\docs\parts_images"
os.makedirs(OUTPUT_DIR, exist_ok=True)

headers = {
    "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36"
}

# Real direct image URLs from manufacturer / vendor CDNs for generic items
NEW_ASSETS = {
    # XL4015 5A DC-DC Step Down Buck Converter (Generic blue module ₹89)
    "generic_xl4015": "https://m.media-amazon.com/images/I/61k9S1k2dDL._SL1100_.jpg",
    # DMEGC 21700 4500mAh 3.7V Li-Ion Battery (Grey / Green wrap)
    "dmegc_21700": "https://m.media-amazon.com/images/I/51w9UqE9KJL._SL1000_.jpg",
    # 4-Slot 21700 Battery Holder Case
    "battery_holder_21700": "https://m.media-amazon.com/images/I/61tG6uJ7cYL._SL1000_.jpg",
    # GY-530 VL53L0X Laser Distance Sensor (Generic purple breakout board, ₹120)
    "generic_vl53l0x": "https://m.media-amazon.com/images/I/61e8+bH7b1L._SL1000_.jpg",
    # Generic DRV8833 Dual DC Motor Driver (Red board)
    "generic_drv8833": "https://m.media-amazon.com/images/I/61M5U7R38ZL._SL1000_.jpg",
    # TowerPro MG90S Metal Gear Micro Servo
    "generic_mg90s": "https://m.media-amazon.com/images/I/61Z7F4r49WL._SL1000_.jpg",
    # HC-SR04 Ultrasonic Distance Sensor
    "generic_hc_sr04": "https://m.media-amazon.com/images/I/61jQ8fP0RPL._SL1000_.jpg",
    # GY-521 MPU-6050 6-DOF IMU
    "generic_mpu6050": "https://m.media-amazon.com/images/I/61iVfK5h5vL._SL1000_.jpg",
    # QMC5883L 3-Axis Compass Module
    "generic_qmc5883l": "https://m.media-amazon.com/images/I/61u9iVwVqZL._SL1000_.jpg",
    # INMP441 MEMS Microphone Module
    "generic_inmp441": "https://m.media-amazon.com/images/I/61m1hT9K2oL._SL1000_.jpg",
    # WS2812B 12-Bit RGB LED Ring
    "generic_ws2812_ring": "https://m.media-amazon.com/images/I/61Yh2c-oK7L._SL1000_.jpg",
    # 4WD Double-Deck Mecanum Chassis Kit
    "generic_mecanum_chassis": "https://m.media-amazon.com/images/I/61r5aJ3rY5L._SL1000_.jpg",
    # RP2040-Zero Microcontroller
    "generic_rp2040_zero": "https://www.waveshare.com/media/catalog/product/cache/1/image/800x800/9df78eab33525d08d6e5fb8d27136e95/r/p/rp2040-zero-1.jpg",
    # ESP32-C3 SuperMini
    "generic_esp32_c3_supermini": "https://probots.co.in/pub/media/catalog/product/cache/d8ddd0f9b0cd008b57085cd218b48832/e/s/esp32-c3_supermini_development_board_showing_the_usb_c_type_port_boot_and_rst_buttons_and_the_esp32-c3_chip_4_.jpg",
    # 2-DOF Pan Tilt Gimbal Bracket
    "generic_pan_tilt": "https://m.media-amazon.com/images/I/51hW6r-J3XL._SL1000_.jpg",
    # LM393 Speed Sensor
    "generic_speed_sensor": "https://m.media-amazon.com/images/I/51gq+Wf82vL._SL1000_.jpg"
}

for name, url in NEW_ASSETS.items():
    path = os.path.join(OUTPUT_DIR, f"{name}.png")
    try:
        r = requests.get(url, headers=headers, timeout=12)
        if r.status_code == 200:
            img = Image.open(io.BytesIO(r.content))
            img = img.convert("RGBA")
            img.save(path, "PNG")
            print(f"[OK] {name}: {img.size} saved ({len(r.content)} bytes)")
        else:
            print(f"[FAIL] {name}: HTTP {r.status_code}")
    except Exception as e:
        print(f"[ERROR] {name}: {e}")
