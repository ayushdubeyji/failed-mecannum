import re

path = r'C:\Users\dell\Desktop\rover\index.html'
with open(path, 'r', encoding='utf-8') as f:
    content = f.read()

# 1. Update card title and add resolution dropdown
old_card_head = """        <!-- Card 3.5: Pi 3B+ 5MP Optical Feed & UART Link HUD -->
        <div class="card" id="card-pi-cam">
            <div class="card-title" style="display: flex; justify-content: space-between; align-items: center; cursor: pointer;" onclick="togglePiCamCard()">
                <div style="display: flex; align-items: center; gap: 8px;">
                    <span id="picam-status-dot" style="display: inline-block; width: 8px; height: 8px; border-radius: 50%; background: #ef4444; box-shadow: 0 0 8px #ef4444;"></span>
                    <span>Pi 3B+ 5MP Feed & UART</span>
                </div>
                <div style="display: flex; align-items: center; gap: 8px;">
                    <span id="picam-badge" class="badge offline" style="font-size: 0.7rem; padding: 2px 8px;">OFFLINE</span>
                    <button id="picam-fs-btn" title="Toggle Fullscreen FPV" onclick="togglePiCamFullscreen(event)" style="background: none; border: none; color: var(--text-dim); font-size: 0.85rem; cursor: pointer; padding: 2px 4px;">⛶</button>
                    <button id="picam-collapse-btn" style="background: none; border: none; color: var(--text-dim); font-size: 0.85rem; cursor: pointer;">▼</button>
                </div>
            </div>"""

new_card_head = """        <!-- Card 3.5: Arducam IMX519 Pan-Tilt Feed & Link HUD -->
        <div class="card" id="card-pi-cam">
            <div class="card-title" style="display: flex; justify-content: space-between; align-items: center; cursor: pointer;" onclick="togglePiCamCard()">
                <div style="display: flex; align-items: center; gap: 8px;">
                    <span id="picam-status-dot" style="display: inline-block; width: 8px; height: 8px; border-radius: 50%; background: #ef4444; box-shadow: 0 0 8px #ef4444;"></span>
                    <span>Arducam IMX519 Pan-Tilt Feed & Link</span>
                </div>
                <div style="display: flex; align-items: center; gap: 8px;">
                    <select id="cam-res-select" onclick="event.stopPropagation()" onchange="changeCamResolution(this.value)" style="background: rgba(15,23,42,0.9); color: #38bdf8; border: 1px solid #334155; border-radius: 4px; padding: 2px 6px; font-size: 0.70rem; outline: none; cursor: pointer;">
                        <option value="640x480">640x480 (VGA 60FPS)</option>
                        <option value="1280x720" selected>1280x720 (720p HD)</option>
                        <option value="1920x1080">1920x1080 (1080p FHD)</option>
                        <option value="2328x1748">2328x1748 (16MP Native)</option>
                    </select>
                    <span id="picam-badge" class="badge offline" style="font-size: 0.7rem; padding: 2px 8px;">OFFLINE</span>
                    <button id="picam-fs-btn" title="Toggle Fullscreen FPV" onclick="togglePiCamFullscreen(event)" style="background: none; border: none; color: var(--text-dim); font-size: 0.85rem; cursor: pointer; padding: 2px 4px;">⛶</button>
                    <button id="picam-collapse-btn" style="background: none; border: none; color: var(--text-dim); font-size: 0.85rem; cursor: pointer;">▼</button>
                </div>
            </div>"""

if old_card_head in content:
    content = content.replace(old_card_head, new_card_head)
    print("Replaced card header directly")
else:
    # Normalize CRLF to LF
    content_lf = content.replace('\r\n', '\n')
    old_lf = old_card_head.replace('\r\n', '\n')
    new_lf = new_card_head.replace('\r\n', '\n')
    if old_lf in content_lf:
        content = content_lf.replace(old_lf, new_lf)
        print("Replaced card header with LF normalization")
    else:
        print("Warning: old card header pattern not found!")

# 2. Add changeCamResolution JS function
res_func = """
        let currentCamRes = '1280x720';
        function changeCamResolution(newRes) {
            currentCamRes = newRes;
            console.log('[CAM] Changing resolution to:', newRes);
            const img = document.getElementById('picam-stream-img');
            if (img) {
                img.src = 'http://192.168.0.103:8081/stream?res=' + newRes + '&t=' + Date.now();
            }
            fetch('/api/pi_cam/resolution?res=' + encodeURIComponent(newRes)).catch(e => console.warn('Res notify error:', e));
        }
"""

if 'function changeCamResolution' not in content:
    content = content.replace('function togglePiCamCard() {', res_func + '\n        function togglePiCamCard() {')
    print("Added changeCamResolution function")

# 3. Add procedural rover body to initThree() so rover is NEVER invisible
# Look for: roverMesh.add(compassRing);
procedural_chassis_code = """
            // High-precision procedural 3D Mecanum Rover (200mm x 155mm x 11mm clearance)
            const proceduralRoverGroup = new THREE.Group();
            proceduralRoverGroup.name = 'proceduralRoverModel';

            // 1. Chassis Body (200mm L x 155mm W x 25mm H)
            const chassisGeo = new THREE.BoxGeometry(0.155, 0.025, 0.200);
            const chassisMat = new THREE.MeshStandardMaterial({
                color: 0x1e293b,
                metalness: 0.8,
                roughness: 0.25
            });
            const chassisMesh = new THREE.Mesh(chassisGeo, chassisMat);
            chassisMesh.position.set(0, 0.011 + 0.0125, 0);
            chassisMesh.castShadow = true;
            chassisMesh.receiveShadow = true;
            proceduralRoverGroup.add(chassisMesh);

            // 2. Chassis Top Plate with Glowing Neon Accents
            const topPlateGeo = new THREE.BoxGeometry(0.135, 0.004, 0.180);
            const topPlateMat = new THREE.MeshStandardMaterial({
                color: 0x0f172a,
                metalness: 0.9,
                roughness: 0.2
            });
            const topPlateMesh = new THREE.Mesh(topPlateGeo, topPlateMat);
            topPlateMesh.position.set(0, 0.011 + 0.025 + 0.002, 0);
            proceduralRoverGroup.add(topPlateMesh);

            // 3. Four Mecanum Wheels (Diameter 67mm, Width 35.3mm, Wheelbase 170mm, Track 138mm)
            const wheelRadius = 0.0335;
            const wheelWidth = 0.0353;
            const wheelGeo = new THREE.CylinderGeometry(wheelRadius, wheelRadius, wheelWidth, 24);
            wheelGeo.rotateZ(Math.PI / 2); // Axis along X
            const wheelMat = new THREE.MeshStandardMaterial({
                color: 0x0284c7,
                metalness: 0.7,
                roughness: 0.3
            });
            const treadMat = new THREE.MeshStandardMaterial({
                color: 0x38bdf8,
                wireframe: true
            });

            const wheelOffsets = [
                { name: 'FL', x: -0.069, z: -0.085 },
                { name: 'FR', x:  0.069, z: -0.085 },
                { name: 'RL', x: -0.069, z:  0.085 },
                { name: 'RR', x:  0.069, z:  0.085 }
            ];

            wheelOffsets.forEach(pos => {
                const wHub = new THREE.Mesh(wheelGeo, wheelMat);
                wHub.position.set(pos.x, wheelRadius, pos.z);
                wHub.castShadow = true;
                const wTread = new THREE.Mesh(wheelGeo, treadMat);
                wHub.add(wTread);
                proceduralRoverGroup.add(wHub);
            });

            // 4. Pan-Tilt Arducam IMX519 Mast
            const mastGeo = new THREE.CylinderGeometry(0.008, 0.008, 0.045, 12);
            const mastMat = new THREE.MeshStandardMaterial({ color: 0x475569, metalness: 0.6, roughness: 0.4 });
            const mastMesh = new THREE.Mesh(mastGeo, mastMat);
            mastMesh.position.set(0, 0.011 + 0.025 + 0.0225, -0.040);
            proceduralRoverGroup.add(mastMesh);

            const camHeadGeo = new THREE.BoxGeometry(0.028, 0.028, 0.022);
            const camHeadMat = new THREE.MeshStandardMaterial({ color: 0x0284c7, metalness: 0.5, roughness: 0.3 });
            const camHeadMesh = new THREE.Mesh(camHeadGeo, camHeadMat);
            camHeadMesh.position.set(0, 0.011 + 0.025 + 0.045 + 0.014, -0.040);
            
            const lensGeo = new THREE.CylinderGeometry(0.007, 0.007, 0.010, 16);
            lensGeo.rotateX(Math.PI / 2);
            const lensMat = new THREE.MeshStandardMaterial({ color: 0x10b981, roughness: 0.1 });
            const lensMesh = new THREE.Mesh(lensGeo, lensMat);
            lensMesh.position.set(0, 0, -0.012);
            camHeadMesh.add(lensMesh);
            proceduralRoverGroup.add(camHeadMesh);

            roverMesh.add(proceduralRoverGroup);
"""

if 'proceduralRoverModel' not in content:
    target_needle = 'roverMesh.add(compassRing);'
    content = content.replace(target_needle, target_needle + '\n' + procedural_chassis_code)
    print("Added procedural rover body to roverMesh")

# 4. In loadRoverModel: when authentic model loads, hide procedural chassis
replace_success = """                    roverMesh.add(modelWrapper);
                    statusEl.textContent = '3D Digital Twin Active (Real PBR Rover)';
                    statusEl.style.color = '#10b981';"""

new_success = """                    const proc = roverMesh.getObjectByName('proceduralRoverModel');
                    if (proc) {
                        proc.visible = false;
                    }
                    roverMesh.add(modelWrapper);
                    statusEl.textContent = '3D Digital Twin Active (Real PBR Rover)';
                    statusEl.style.color = '#10b981';"""

if replace_success in content:
    content = content.replace(replace_success, new_success)
    print("Updated GLTF swap logic to hide procedural model on authentic load")

with open(path, 'w', encoding='utf-8') as f:
    f.write(content)

print("[+] index.html patched successfully!")
