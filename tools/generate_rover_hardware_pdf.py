import os
import base64
import glob
from playwright.sync_api import sync_playwright
import pymupdf

IMAGE_DIR = r"C:\Users\dell\Desktop\rover\docs\parts_images"
TEMPLATE_PATH = r"C:\Users\dell\Desktop\rover\tools\template.html"
OUTPUT_HTML = r"C:\Users\dell\Desktop\rover\docs\rover_hardware_guide.html"
OUTPUT_PDF = r"C:\Users\dell\Desktop\rover\docs\MECANUM_ROVER_HARDWARE_PARTS_AND_SCHEMATICS_GUIDE.pdf"

def get_base64_images():
    b64_map = {}
    for img_path in glob.glob(os.path.join(IMAGE_DIR, "*.png")):
        name = os.path.splitext(os.path.basename(img_path))[0]
        with open(img_path, "rb") as f:
            encoded = base64.b64encode(f.read()).decode("utf-8")
            b64_map[name.upper()] = f"data:image/png;base64,{encoded}"
    return b64_map

def main():
    print("[1/4] Loading mined part images...")
    b64_map = get_base64_images()
    print(f"Loaded {len(b64_map)} base64 images.")

    print("[2/4] Reading template and injecting images...")
    with open(TEMPLATE_PATH, "r", encoding="utf-8") as f:
        html = f.read()

    for name, data_uri in b64_map.items():
        placeholder = f"__IMG_{name}__"
        html = html.replace(placeholder, data_uri)

    with open(OUTPUT_HTML, "w", encoding="utf-8") as f:
        f.write(html)
    print(f"HTML written to {OUTPUT_HTML} ({len(html)} bytes).")

    print("[3/4] Rendering pixel-perfect PDF via Playwright Chromium...")
    with sync_playwright() as p:
        browser = p.chromium.launch()
        page = browser.new_page()
        page.goto(f"file:///{OUTPUT_HTML.replace(os.sep, '/')}", wait_until="networkidle")
        page.pdf(
            path=OUTPUT_PDF,
            format="A4",
            print_background=True,
            margin={"top": "10mm", "bottom": "12mm", "left": "10mm", "right": "10mm"}
        )
        browser.close()
    print(f"PDF successfully rendered to {OUTPUT_PDF}!")

    print("[4/4] Verifying generated PDF with PyMuPDF...")
    doc = pymupdf.open(OUTPUT_PDF)
    print(f"Total Pages: {doc.page_count}")
    for idx, page in enumerate(doc):
        text = page.get_text()
        img_list = page.get_images()
        print(f"Page {idx+1}: {len(text)} chars of text, {len(img_list)} images, Rect: {page.rect}")
    doc.close()
    print("PDF verification complete!")

if __name__ == "__main__":
    main()
