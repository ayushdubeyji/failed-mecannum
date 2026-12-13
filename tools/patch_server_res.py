path = r'C:\Users\dell\Desktop\rover\web_telemetry_server.py'
with open(path, 'r', encoding='utf-8') as f:
    text = f.read()

target = '    return Response(content=data, media_type="image/jpeg", headers={"Cache-Control": "no-store", "X-Camera-Status": "live"}, status_code=200)'

new_code = '''    return Response(content=data, media_type="image/jpeg", headers={"Cache-Control": "no-store", "X-Camera-Status": "live"}, status_code=200)

current_pi_cam_resolution = "1280x720"

@app.get("/api/pi_cam/resolution")
@app.post("/api/pi_cam/resolution")
async def set_or_get_pi_cam_resolution(res: str = None):
    global current_pi_cam_resolution
    if res:
        current_pi_cam_resolution = res
        logger.info(f"[CAMERA] Set active resolution to {res}")
        for ip in PI_CAM_IPS:
            try:
                req = urllib.request.Request(f"http://{ip}:8081/set_resolution?res={res}", headers={"Connection": "close"})
                urllib.request.urlopen(req, timeout=0.8)
                break
            except Exception:
                pass
    return {"status": "ok", "resolution": current_pi_cam_resolution}'''

if target in text:
    text = text.replace(target, new_code, 1)
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)
    print("Added resolution endpoint to web_telemetry_server.py")
else:
    print("Target not found!")
