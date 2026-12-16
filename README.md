# agricultural-detector
 ESP32 soil and crop advisor made by Reader-sriu for farmers and Tech Enthusiasts.
Agricultural Detector (v10.1)

Created by Reader-sriu (https://github.com/Reader-sriu) — a 13-year-old Tech Enthusiast and student maker.

An offline, low-cost ESP32-based smart soil diagnostic and crop advisory system built for farmers and Tech Enthusiasts. It measures live root-zone soil moisture, temperature, and humidity, supports manual soil pH entry (4.0 – 9.0) with flash memory saving, compares conditions against an onboard 60-crop database, and hosts an offline Wi-Fi web dashboard at http://192.168.4.1 (Hotspot: AGRI-DETECTOR-v10.1, Password: 12345678).

Hardware Button Controls & Manual pH Entry

Physical 3-Button Controls
- Button 1 (Mode — GPIO 14):
  - Short Press: Cycle through the 6 LCD modes (Moisture/pH → Weather → Ornamental → Food Crops → Soil Advice → Pump Timer) & dismiss alerts
  - Hold (0.8s): Turn LCD & system power ON / OFF (Sleep mode)
- Button 2 (Scroll / +pH — GPIO 12):
  - Short Press: Increase Soil pH by +0.1 (4.0 to 9.0) in Mode 0, or scroll to the next plant, tip, or pump preset in lists
  - Hold (0.55s) in Mode 0: Rapidly auto-scroll Soil pH values (auto-saves to flash memory on release)
- Button 3 (Select / Action — GPIO 13):
  - Short Press: Add or remove selected crops in plant lists, trigger a full sensor rescan in Weather Mode, or start/pause the irrigation timer in Pump Mode
  - Hold (0.9s): Reset all saved plants (0 Plants Saved)

Manual Soil pH Adjustment
- On-Device Entry: Since low-cost analog probes do not measure chemical pH directly, users test their soil using pH strips or a pH meter and enter the exact value (4.0 to 9.0) using Button 2 on the main screen.
- Web Dashboard Entry: Connected phones can also fine-tune the soil pH smoothly using the interactive slider or -0.1 / +0.1 buttons at http://192.168.4.1.
- Auto-Save & Live Re-Evaluation: Every pH change is saved automatically into the ESP32's non-volatile flash memory (Preferences) and immediately checks if any selected crops are at risk.

ESP32 Wiring (Right-Hand Header)
- 16×2 I2C LCD: GPIO 26 (SDA), GPIO 27 (SCL) — I2C Address 0x27
- Soil Moisture Sensor: GPIO 34 — 12-bit ADC Analog Input
- DHT11 Sensor: GPIO 32 — Temperature & Humidity
- 3-Pin Piezo Buzzer: GPIO 25 — Audio feedback & warnings
- Mode / Power Button: GPIO 14 — Internal INPUT_PULLUP
- Scroll / +pH Button: GPIO 12 — Internal INPUT_PULLUP
- Select / Pump / Reset: GPIO 13 — Internal INPUT_PULLUP

Required Arduino Libraries
Install these via the Arduino IDE Library Manager before uploading:
- LiquidCrystal I2C (by Frank de Brabander)
- DHT sensor library (by Adafruit) + Adafruit Unified Sensor

License
Released under the MIT License — free to use, modify, and build upon for educational and agricultural projects.

