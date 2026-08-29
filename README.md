<div align="center">
  
  <!-- BANNER -->
  <img src="https://github.com/user-attachments/assets/561e1edc-20cb-4822-a0e2-1db37e124fc3" width="800" alt="Universal M5-ActionRemote Banner">
  
  <br>

  [![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
  [![Platform](https://img.shields.io/badge/Platform-ESP32-blue.svg)](https://espressif.com/en/products/socs/esp32)
  [![Framework](https://img.shields.io/badge/Framework-PlatformIO-orange.svg)](https://platformio.org/)
  [![Hardware](https://img.shields.io/badge/Hardware-M5StickC_PLUS2-red.svg)](https://m5stack.com/)

</div>

<br>

> *Turn your M5StickC PLUS2 into a universal powerhouse. This custom firmware reverse-engineers and integrates multiple proprietary camera protocols into a single, lag-free control hub.*

<div align="center">
  
  <!-- HERO IMAGE: Main Menu -->
  <img src="https://github.com/user-attachments/assets/f046826c-41d9-43b5-8996-28144e28b182" width="500" alt="M5StickC PLUS2 Main Menu">
  <br>
  <em>M5StickC PLUS2 running Universal ActionRemote firmware.</em>
  
</div>

## 🚀 Key Features

* **🧠 Dual-Core FreeRTOS Architecture:** UI rendering and network protocols (Wi-Fi/BLE) run on separate cores. The interface never freezes, even during heavy HTTP requests or BLE handshakes.
* **🌐 Universal Protocol Support:** 
  * **GoPro:** Open GoPro 2.0 (BLE / Wi-Fi)
  * **Insta360:** Reverse-engineered GATT characteristics (BLE)
  * **DJI Osmo & SJCAM:** Wi-Fi / HTTP API integration
* **🛡️ Secure by Design:** Wi-Fi credentials and API keys are strictly decoupled from the main source code. Your secrets never leak to version control.
* **⚡ Instant Wake & Connect:** Optimized boot sequence to get you connected to your camera in seconds.

---

## 📸 Supported Cameras & Protocols

<div align="center">
  <table>
    <tr>
      <td align="center"><b>BLE Protocols</b></td>
      <td align="center"><b>Wi-Fi Protocols</b></td>
    </tr>
    <tr>
      <td><img src="https://github.com/user-attachments/assets/6a19c0d3-8983-488f-aa81-28536c0bb591" width="300" alt="BLE Camera Menu"></td>
      <td><img src="https://github.com/user-attachments/assets/25b7121e-bef5-442f-b7a5-5a76e3c2ac49" width="300" alt="WiFi Camera Menu"></td>
    </tr>
  </table>
</div>

| Brand | Protocol | Status | Notes |
| :--- | :---: | :---: | :--- |
| **GoPro** (Hero 5+) | BLE / Wi-Fi | 🟢 Active | Full CQ_COMMAND support |
| **Insta360** | BLE | 🟢 Active | Custom UUID integrations |
| **DJI** (Osmo Action) | Wi-Fi (HTTP) | 🟢 Active | Requires AP connection |
| **SJCAM** | Wi-Fi (HTTP) | 🟢 Active | Requires AP connection |

---

## 🎮 Controls & Mapping

The interface is designed for quick, one-handed operation using the M5StickC PLUS2 hardware buttons.

<div align="center">
  <img src="https://github.com/user-attachments/assets/89119642-a563-4765-8b8d-1f9aec43fcfb" width="400" alt="Controls Menu">
</div>

* **Button A (Front):** Enter / Shutter (Hold to Link)
* **Button B (Side):** Next / Mode (Hold to go Back)
* **Double Press B:** Camera Off

---

## 🖼️ Interface Gallery

<div align="center">
  <table>
    <tr>
      <td align="center"><b>Wi-Fi Mode</b></td>
      <td align="center"><b>Bluetooth (BLE) Mode</b></td>
      <td align="center"><b>System Config</b></td>
    </tr>
    <tr>
      <td><img src="https://github.com/user-attachments/assets/960bcb69-b535-4282-b1c1-8f91e5f25c58" width="250" alt="WiFi Mode"></td>
      <td><img src="https://github.com/user-attachments/assets/686341e1-b283-4290-b4d2-236a93ce1ef3" width="250" alt="BLE Mode"></td>
      <td><img src="https://github.com/user-attachments/assets/7d7d3bec-dcae-4c23-a98b-07bd16cb567e" width="250" alt="Config Mode"></td>
    </tr>
  </table>
</div>

---

## 💻 Installation & Comprehensive Setup Guide

This project is built from the ground up using **PlatformIO**. Follow this step-by-step guide to configure the firmware for your specific cameras and flash it to your M5StickC PLUS2.

### Prerequisites
Before you begin, ensure your development environment is ready:
*   [Visual Studio Code](https://code.visualstudio.com/) installed.
*   [PlatformIO IDE](https://platformio.org/install/ide?install=vscode) extension installed in VS Code.
*   **USB Drivers:** Make sure you have the CH9102 / CP210X USB drivers installed on your OS so your computer can recognize the M5StickC PLUS2.

### 1. Clone and Open the Project
Open your terminal and clone the repository:
```bash
git clone [https://github.com/Cnayx/Universal-M5-ActionRemote-Wi-Fi-BLE-.git](https://github.com/Cnayx/Universal-M5-ActionRemote-Wi-Fi-BLE-.git)
```
Open VS Code, go to `File > Open Folder...`, and select the downloaded project folder. PlatformIO will automatically initialize the project and download all required dependencies (like M5Unified, FreeRTOS libs, etc.) defined in the `platformio.ini` file. This might take a minute or two on the first run.

### 2. Configure Your Secrets & Camera Credentials
To connect to cameras like DJI, SJCAM, or GoPro via Wi-Fi, you must enter their Access Point (AP) credentials into the firmware. We use a secure header approach to keep your passwords out of the public eye.

1. In the file explorer on the left, navigate to the `include` folder and open **`AppConfig.h`** (or your designated config header).
2. Locate the network configuration section.
3. Replace the placeholder strings with your actual camera Wi-Fi details. For example:
   ```cpp
   #define GOPRO_WIFI_SSID "Your_GoPro_Hero_XXXX"
   #define GOPRO_WIFI_PASS "Your_GoPro_Password"
   
   #define DJI_WIFI_SSID   "OsmoAction_XXXX"
   #define DJI_WIFI_PASS   "Your_DJI_Password"
   ```
*🛡️ **Security Note:** This repository is configured with a strict `.gitignore`. Any local changes you make to configuration files containing passwords will **not** be tracked or pushed to GitHub. Your secrets stay securely on your computer.*

### 3. Modifying the Code (Optional)
*   **UI/Display:** If you want to change colors, fonts, or menu layouts, you can edit the specific UI components inside the `src/` directory.
*   **Button Mapping:** Physical button logic (Hold, Double Press, etc.) is handled via the M5Unified button states. You can tweak the timing or actions in the main control loop.

### 4. Build and Flash to M5StickC PLUS2
1. Plug your M5StickC PLUS2 into your computer using a data-capable USB Type-C cable.
2. Click on the **PlatformIO icon** (the alien head 👽) in the left sidebar of VS Code.
3. Under `Project Tasks`, expand `env:m5stick-c` (or your specific environment), then expand `General`.
4. Click **Build** to compile the firmware and ensure there are no syntax errors.
5. Click **Upload** to flash the firmware to your device. *(Alternatively, you can just click the right-pointing arrow `→` in the bottom blue status bar).*

### 5. Verify & Debug
Once the upload is 100% complete, the M5StickC PLUS2 will automatically reboot and display the main menu. 
If you want to monitor the background processes (such as BLE handshakes, HTTP responses, or connection errors), click the **Serial Monitor** icon (plug symbol) in the bottom status bar of VS Code. Ensure your baud rate is set to `115200`.

---

## 👨‍💻 Author & License

**Developed by Can Demirci ([@Cnayx](https://github.com/Cnayx))**

This project is licensed under the **[MIT License](LICENSE)**. You are free to use, modify, and distribute this software, provided that the original copyright notice and this permission notice are included in all copies or substantial portions of the software.

<br>

<div align="center">
  <img src="https://media.tenor.com/tuvsSJvyKSoAAAAM/minecraft-steve.gif" width="700" alt="Minecraft Steve">
</div>
