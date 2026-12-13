import os
import requests
from PIL import Image
import io

OUTPUT_DIR = r"C:\Users\dell\Desktop\rover\docs\parts_images"
os.makedirs(OUTPUT_DIR, exist_ok=True)

HEADERS = {
    "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36"
}

PARTS_URLS = {
    "drv8834_driver": "https://a.pololu-files.com/picture/0J4348.1200.jpg",
    "drv8834_schematic": "https://a.pololu-files.com/picture/0J4350.1200.png",
    "drv8834_pinout": "https://a.pololu-files.com/picture/0J4347.1200.jpg",
    "drv8833_driver": "https://a.pololu-files.com/picture/0J3864.1200.jpg",
    "drv8833_schematic": "https://a.pololu-files.com/picture/0J3872.1200.png",
    "mecanum_chassis": "https://probots.co.in/pub/media/catalog/product/cache/d8ddd0f9b0cd008b57085cd218b48832/m/e/mecanum_wheel_aluminum_double_chassis_car_diy_unassembled_robot_kit-5.jpg",
    "mecanum_wheels": "https://dfimg.dfrobot.com/enshop/FIT0765/FIT0765_Main_01.jpg",
    "tt_motors": "https://cdn-shop.adafruit.com/413x309/3777-00.jpg",
    "raspberry_pi_pico": "https://cdn-shop.adafruit.com/970x728/4864-00.jpg",
    "rp2040_zero": "https://www.waveshare.com/media/catalog/product/cache/1/image/800x800/9df78eab33525d08d6e5fb8d27136e95/r/p/rp2040-zero-1.jpg",
    "esp32_c3_supermini": "https://probots.co.in/pub/media/catalog/product/cache/d8ddd0f9b0cd008b57085cd218b48832/e/s/esp32-c3_supermini_development_board_showing_the_usb_c_type_port_boot_and_rst_buttons_and_the_esp32-c3_chip_4_.jpg",
    "raspberry_pi_3b_plus": "https://www.waveshare.com/media/catalog/product/cache/1/image/800x800/9df78eab33525d08d6e5fb8d27136e95/r/p/rpi3-b-plus-1_2.jpg",
    "arducam_imx519": "https://www.uctronics.com/media/catalog/product/cache/f16269e76514986618cdfcfa729ea40d/b/0/b0449.jpg",
    "mg90s_servo": "https://cdn-shop.adafruit.com/310x233/1143-08.jpg",
    "pan_tilt_gimbal": "https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2017/02/1719.jpg",
    "vl53l0x_tof": "https://www.waveshare.com/media/catalog/product/cache/1/image/800x800/9df78eab33525d08d6e5fb8d27136e95/v/l/vl53l0x-distance-sensor-1.jpg",
    "hc_sr04_ultrasonic": "https://cdn-shop.adafruit.com/product-videos/1024x768/3942-04.jpg",
    "ld2402_radar": "https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2025/02/R207550-1.png",
    "mpu6050_imu": "https://cdn-shop.adafruit.com/product-videos/1024x768/3886-06.jpg",
    "mmc5603_magnetometer": "https://cdn-shop.adafruit.com/970x728/5579-06.jpg",
    "inmp441_mic": "https://robu-prod-media.s3.ap-south-1.amazonaws.com/product/975775/u7jG9BPNykSNVCtbURpnERshWrYCm4AnlAG7Qpb1.webp",
    "max98357a_amp": "https://cdn-shop.adafruit.com/640x480/3006-04.jpg",
    "speaker_3w": "https://cdn-shop.adafruit.com/640x480/3351-01.jpg",
    "ws2812b_leds": "http://quartzcomponents.com/cdn/shop/products/LED-STRIP-WS2812B_addbe2a3-8005-4807-81ec-2b672ae208c6.jpg?v=1681122592",
    "74ahct125_shifter": "https://cdn-shop.adafruit.com/970x728/1787-02.jpg",
    "lm393_speed_encoder": "http://quartzcomponents.com/cdn/shop/products/IR-speed-sensor-module.jpg?v=1645977087",
    "lm2596_buck": "https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2016/03/5-54.jpg",
    "lipo_battery": "https://chinahobbyline.com/cdn/shop/files/S220402BK.jpg?v=1767604040"
}

def download_and_save(name, url):
    target_path = os.path.join(OUTPUT_DIR, f"{name}.png")
    try:
        resp = requests.get(url, headers=HEADERS, timeout=15)
        if resp.status_code == 200:
            img = Image.open(io.BytesIO(resp.content))
            img = img.convert("RGBA")
            img.save(target_path, "PNG")
            print(f"[OK] {name}: {img.size} saved to {target_path}")
            return True
        else:
            print(f"[FAIL] {name}: HTTP {resp.status_code}")
            return False
    except Exception as e:
        print(f"[ERROR] {name}: {e}")
        return False

if __name__ == "__main__":
    success_count = 0
    for name, url in PARTS_URLS.items():
        if download_and_save(name, url):
            success_count += 1
    print(f"\nCompleted: {success_count}/{len(PARTS_URLS)} images successfully mined.")
