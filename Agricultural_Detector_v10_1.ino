#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Preferences.h>
// --- 100% RIGHT-HAND SIDE PIN DEFINITIONS ---
#define I2C_SDA 26      // Right side: GPIO 26
#define I2C_SCL 27      // Right side: GPIO 27
#define PIN_MOISTURE 34 // Right side: GPIO 34 (Analog Input)
#define DHTPIN 32       // Right side: GPIO 32
#define DHTTYPE DHT11
#define BUZZER_PIN 25   // Right side: GPIO 25 (3-pin Buzzer I/O)
#define BTN_MODE 14     // Right side: GPIO 14 (Button 1: Mode / Hold Power)
#define BTN_SCROLL 12   // Right side: GPIO 12 (Button 2: Scroll / +pH)
#define BTN_SELECT 13   // Right side: GPIO 13 (Button 3: Select / Pump / Hold Reset)
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
Preferences prefs;
WebServer server(80);
DNSServer dnsServer;
// ESP32 12-bit ADC Calibration (0 - 4095)
const int AIR_DRY_RAW   = 3750; // >= 3750 in open air -> strictly 0%
const int WATER_WET_RAW = 1100; // <= 1100 in water -> 100%
const unsigned long SCAN_INTERVAL_SEC = 600UL;
const unsigned long SOIL_POLL_MS      = 400UL;
const unsigned long DEBOUNCE_MS       = 30UL;
struct Plant {
const char* name;
uint8_t type; // 0 = Ornamental (30), 1 = Food Crops (30)
uint8_t minMoist;
uint8_t maxMoist;
uint8_t minPh10;
uint8_t maxPh10;
int8_t minTemp;
int8_t maxTemp;
};
const uint8_t TOTAL_PLANTS = 60;
const Plant plantDB[] = {
// --- 30 ORNAMENTAL & GARDEN PLANTS (Index 0 - 29) ---
{"Snake Plant",   0,  5,  55, 50, 80, 12, 42},
{"Aloe Vera",     0,  5,  50, 55, 85, 14, 42},
{"Jade Plant",    0,  5,  50, 55, 80, 12, 40},
{"Cactus",        0,  5,  40, 55, 78, 15, 45},
{"Bougainvillea", 0, 15,  70, 55, 78, 15, 42},
{"Lavender",      0, 15,  60, 60, 82, 10, 36},
{"Periwinkle",    0, 20,  75, 55, 78, 15, 42},
{"Spider Plant",  0, 30,  85, 55, 78, 12, 38},
{"Marigold",      0, 30,  85, 55, 78, 14, 40},
{"Rubber Plant",  0, 30,  85, 50, 75, 15, 38},
{"Sunflower",     0, 30,  85, 58, 78, 16, 40},
{"Zinnia",        0, 30,  80, 55, 75, 16, 40},
{"Croton",        0, 35,  85, 50, 72, 16, 38},
{"Rose",          0, 35,  85, 55, 72, 10, 38},
{"Jasmine",       0, 35,  90, 55, 78, 16, 42},
{"Chrysanthemum", 0, 35,  85, 55, 75, 12, 36},
{"Dahlia",        0, 35,  85, 58, 75, 14, 36},
{"Geranium",      0, 30,  80, 58, 75, 12, 35},
{"Petunia",       0, 35,  85, 55, 72, 12, 35},
{"Ixora",         0, 40,  90, 50, 68, 18, 40},
{"Hibiscus",      0, 40,  95, 55, 75, 16, 42},
{"Areca Palm",    0, 40,  90, 55, 75, 16, 38},
{"Bamboo Palm",   0, 40,  90, 55, 75, 15, 38},
{"Money Plant",   0, 35, 100, 55, 80, 15, 42},
{"Peace Lily",    0, 45, 100, 50, 72, 16, 36},
{"Orchid",        0, 45,  90, 50, 68, 16, 35},
{"Coleus",        0, 45,  95, 55, 75, 16, 38},
{"Boston Fern",   0, 50, 100, 48, 70, 15, 35},
{"Canna Lily",    0, 55, 100, 55, 78, 16, 42},
{"Lotus",         0, 75, 100, 55, 78, 18, 42},
// --- 30 FOOD CROPS, VEGETABLES, FRUITS & SPICES (Index 30 - 59) ---
{"Garlic",        1, 25,  75, 55, 78, 10, 34},
{"Onion",         1, 30,  80, 55, 75, 12, 36},
{"Chili Pepper",  1, 30,  85, 55, 75, 18, 42},
{"Mustard",       1, 30,  80, 58, 78, 10, 34},
{"Drumstick",     1, 25,  80, 55, 80, 18, 44},
{"Okra (Bhindi)", 1, 35,  90, 58, 78, 20, 42},
{"Basil (Tulsi)", 1, 35,  90, 55, 78, 16, 40},
{"Maize (Corn)",  1, 35,  85, 55, 75, 16, 40},
{"Wheat",         1, 35,  80, 60, 78, 10, 32},
{"Fenugreek",     1, 35,  85, 58, 78, 10, 34},
{"Brinjal",       1, 40,  90, 55, 72, 18, 40},
{"Tomato",        1, 40,  90, 55, 72, 15, 38},
{"Coriander",     1, 40,  90, 58, 75, 10, 34},
{"Carrot",        1, 40,  85, 55, 72, 10, 32},
{"Radish",        1, 40,  85, 58, 75, 10, 34},
{"Bitter Gourd",  1, 40,  90, 58, 75, 18, 40},
{"Bottle Gourd",  1, 40,  90, 60, 78, 18, 40},
{"Pumpkin",       1, 40,  90, 58, 75, 18, 40},
{"Green Peas",    1, 40,  85, 60, 78, 10, 30},
{"Mango",         1, 35,  85, 55, 75, 18, 44},
{"Potato",        1, 45,  90, 48, 70, 10, 32},
{"Cucumber",      1, 45,  95, 55, 75, 16, 38},
{"Cabbage",       1, 45,  90, 60, 78, 10, 30},
{"Cauliflower",   1, 45,  90, 60, 78, 10, 30},
{"Turmeric",      1, 45,  95, 50, 72, 18, 38},
{"Ginger",        1, 45,  95, 52, 70, 18, 36},
{"Spinach",       1, 45, 100, 60, 78, 10, 34},
{"Mint (Pudina)", 1, 50, 100, 55, 78, 14, 38},
{"Banana",        1, 50,  95, 55, 75, 18, 40},
{"Paddy (Rice)",  1, 65, 100, 50, 75, 20, 42}
};
const Plant* getPlant(uint8_t idx) { return (plantDB + idx); }
uint8_t screenMode = 0;
uint8_t ph10 = 65;
uint64_t selectedMask = 0ULL;
bool phDirty = false;
bool needsRedraw = true;
bool browseOverride = false;
// Connected Device Tracking (0 = None, 1 = Laptop, 2 = Phone)
uint8_t connectedDeviceType = 0;
unsigned long lastClientPingMs = 0;
unsigned long deviceBannerUntilMs = 0;
bool plantWarnActive = false;
bool plantWarnDismissed = false;
uint8_t warnReason = 0;
int8_t warnPlantIdx = -1;
unsigned long lastWarnBeepMs = 0;
bool systemOff = false;
bool backlightOn = true;
bool btn1State = HIGH, btn1LastRaw = HIGH, btn1HoldUsed = false;
unsigned long btn1DebounceMs = 0, btn1DownMs = 0;
bool btn2State = HIGH, btn2LastRaw = HIGH;
unsigned long btn2DebounceMs = 0, btn2DownMs = 0, lastBtn2RepeatMs = 0;
bool btn3State = HIGH, btn3LastRaw = HIGH, btn3HoldUsed = false;
unsigned long btn3DebounceMs = 0, btn3DownMs = 0;
unsigned long lastSecondTickMs = 0;
unsigned long lastSoilPollMs = 0;
uint16_t secondsUntilScan = SCAN_INTERVAL_SEC;
uint8_t moistPct = 0;
int16_t prevMoistPct = -1;
bool soilError = false;
int8_t lastTemp = 27;
uint8_t lastHum = 65;
bool dhtError = false;
uint8_t listCursor = 0;
uint8_t tipCursor = 0;
const uint8_t pumpPresets[] = {1, 10, 15, 25, 60, 120};
uint8_t pumpPresetIdx = 0;
bool pumpRunning = false;
bool pumpPaused = false;
bool pumpFinished = false;
uint16_t pumpRemainingSec = 0;
int8_t lastAlarmStep = -1;
bool isPlantSelected(uint8_t idx) {
if (idx >= TOTAL_PLANTS) return false;
return (selectedMask & (1ULL << idx)) != 0;
}
uint8_t getSelectedCount() {
uint8_t count = 0;
for (uint8_t i = 0; i < TOTAL_PLANTS; i++) {
if (selectedMask & (1ULL << i)) count++;
}
return count;
}
int8_t getNthSelectedPlant(uint8_t n) {
uint8_t found = 0;
for (uint8_t i = 0; i < TOTAL_PLANTS; i++) {
if (selectedMask & (1ULL << i)) {
if (found == n) return i;
found++;
}
}
return -1;
}
void beepClick()  { tone(BUZZER_PIN, 1800, 18); }
void beepAction() { tone(BUZZER_PIN, 2300, 22); }
void beepSaved()  { tone(BUZZER_PIN, 1500, 45); delay(50); tone(BUZZER_PIN, 2400, 75); }
void formatTimerDisplay(uint16_t totalSec, char* buf) {
if (totalSec >= 3600) snprintf(buf, 6, "%dh%02d", totalSec / 3600, (totalSec % 3600) / 60);
else snprintf(buf, 6, "%02d:%02d", totalSec / 60, totalSec % 60);
}
void updateClientDevice() {
if (server.hasArg("dev")) {
String d = server.arg("dev");
uint8_t newType = (d == "Phone") ? 2 : 1;
if (newType != connectedDeviceType) {
connectedDeviceType = newType;
deviceBannerUntilMs = millis() + 2500UL;
tone(BUZZER_PIN, 2000, 40);
needsRedraw = true;
}
lastClientPingMs = millis();
}
}
void takeSoilReading() {
analogRead(PIN_MOISTURE);
delayMicroseconds(200);
uint32_t total = 0;
for (uint8_t i = 0; i < 10; i++) total += analogRead(PIN_MOISTURE);
uint16_t rawMoist = total / 10;
if (rawMoist <= 20) {
soilError = true;
moistPct = 0;
} else if (rawMoist >= AIR_DRY_RAW) {
soilError = false;
moistPct = 0;
} else {
soilError = false;
uint16_t clamped = constrain(rawMoist, WATER_WET_RAW, AIR_DRY_RAW);
uint8_t newPct = map(clamped, AIR_DRY_RAW, WATER_WET_RAW, 1, 100);
if (newPct <= 3 && moistPct == 0) moistPct = 0;
else if (abs((int16_t)newPct - (int16_t)moistPct) >= 2 || moistPct == 0) moistPct = newPct;
}
}
void takeDhtReading() {
float t = dht.readTemperature();
float h = dht.readHumidity();
if (isnan(t) || isnan(h)) dhtError = true;
else { dhtError = false; lastTemp = (int8_t)t; lastHum = (uint8_t)h; }
}
void playStartupSequence() {
lcd.clear();
lcd.setCursor(0, 0); lcd.print("  AGRICULTURAL  ");
lcd.setCursor(0, 1); lcd.print(" DETECTOR v10.1 ");
tone(BUZZER_PIN, 1760, 80); delay(120);
tone(BUZZER_PIN, 2093, 120);
delay(1200);
for (uint8_t i = 0; i < 2; i++) {
lcd.clear();
lcd.setCursor(0, 0); lcd.print("  PLEASE CHECK  ");
lcd.setCursor(0, 1); lcd.print("   THE SOIL pH  ");
tone(BUZZER_PIN, 1850, 90);
delay(1510);
lcd.clear();
delay(400);
}
}
bool isPlantMatch(uint8_t idx) {
if (soilError || moistPct == 0) return false;
int8_t t = dhtError ? 27 : lastTemp;
const Plant* p = getPlant(idx);
return (moistPct >= p->minMoist && moistPct <= p->maxMoist &&
ph10 >= p->minPh10 && ph10 <= p->maxPh10 &&
t >= p->minTemp && t <= p->maxTemp);
}
void evaluateChosenPlantsSuitability() {
uint8_t selCount = getSelectedCount();
if (selCount == 0 || soilError) {
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
return;
}
uint8_t foundReason = 0;
int8_t foundIdx = -1;
for (uint8_t i = 0; i < TOTAL_PLANTS; i++) {
if (!isPlantSelected(i)) continue;
const Plant* p = getPlant(i);
if (moistPct < p->minMoist)      { foundReason = 1; foundIdx = i; break; }
else if (ph10 > p->maxPh10)      { foundReason = 3; foundIdx = i; break; }
else if (ph10 < p->minPh10)      { foundReason = 4; foundIdx = i; break; }
else if (moistPct > p->maxMoist) { foundReason = 2; foundIdx = i; break; }
}
if (foundReason != 0) {
if (foundReason != warnReason || foundIdx != warnPlantIdx) plantWarnDismissed = false;
warnReason = foundReason;
warnPlantIdx = foundIdx;
if (!plantWarnDismissed && !plantWarnActive) {
plantWarnActive = true;
lastWarnBeepMs = 0;
if (systemOff) { systemOff = false; lcd.display(); lcd.backlight(); backlightOn = true; }
needsRedraw = true;
}
} else if (plantWarnActive || warnReason != 0) {
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
needsRedraw = true;
}
}
void triggerFullSensorRescan() {
if (!systemOff) { lcd.backlight(); backlightOn = true; }
lcd.clear();
lcd.setCursor(0, 0); lcd.print("SCANNING ALL... ");
lcd.setCursor(0, 1); lcd.print("Please Wait...  ");
tone(BUZZER_PIN, 1400, 50);
takeSoilReading();
takeDhtReading();
plantWarnDismissed = false;
evaluateChosenPlantsSuitability();
prevMoistPct = moistPct;
secondsUntilScan = SCAN_INTERVAL_SEC;
lcd.setCursor(0, 1); lcd.print("Sensors Updated!");
tone(BUZZER_PIN, 2100, 80);
delay(400);
lcd.clear();
lastSecondTickMs = millis();
needsRedraw = true;
}
void toggleCurrentPlantSelection() {
if (screenMode != 2 && screenMode != 3) return;
uint8_t chosenIdx = (screenMode == 2) ? listCursor : (30 + listCursor);
const Plant* p = getPlant(chosenIdx);
lcd.clear();
if (isPlantSelected(chosenIdx)) {
selectedMask &= ~(1ULL << chosenIdx);
prefs.putULong64("mask64", selectedMask);
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
tone(BUZZER_PIN, 1600, 50); delay(60); tone(BUZZER_PIN, 1000, 80);
lcd.setCursor(0, 0); lcd.print("REMOVED ("); lcd.print(getSelectedCount()); lcd.print(" Sel)");
lcd.setCursor(0, 1); lcd.print(p->name);
delay(650);
evaluateChosenPlantsSuitability();
} else {
selectedMask |= (1ULL << chosenIdx);
prefs.putULong64("mask64", selectedMask);
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
beepSaved();
lcd.setCursor(0, 0); lcd.print("ADDED! ("); lcd.print(getSelectedCount()); lcd.print(" Sel) ");
lcd.setCursor(0, 1); lcd.print(p->name);
delay(700);
evaluateChosenPlantsSuitability();
}
lastSecondTickMs = millis();
needsRedraw = true;
}
void resetAllPlants() {
selectedMask = 0ULL;
prefs.putULong64("mask64", selectedMask);
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
tipCursor = 0;
tone(BUZZER_PIN, 1600, 60); delay(60); tone(BUZZER_PIN, 1100, 90);
lcd.clear();
lcd.setCursor(0, 0); lcd.print("ALL PLANTS RESET");
lcd.setCursor(0, 1); lcd.print("0 Plants Saved  ");
delay(800);
lastSecondTickMs = millis();
needsRedraw = true;
}
void scrollNextItem() {
if (screenMode == 2 || screenMode == 3) {
listCursor = (listCursor + 1) % 30;
} else if (screenMode == 4) {
uint8_t totalTips = 3 + getSelectedCount();
if (totalTips < 4) totalTips = 4;
tipCursor = (tipCursor + 1) % totalTips;
} else if (screenMode == 5 && !pumpRunning) {
if (pumpPaused) { pumpPaused = false; pumpRemainingSec = 0; }
else { pumpPresetIdx = (pumpPresetIdx + 1) % 6; }
}
}
void drawScreen() {
if (systemOff) return;
char l1[17];
char l2[17];
char* line1 = l1;
char* line2 = l2;
memset(line1, ' ', 16); *(line1 + 16) = '\0';
memset(line2, ' ', 16); *(line2 + 16) = '\0';
if (millis() < deviceBannerUntilMs && connectedDeviceType > 0) {
snprintf(line1, 17, "  CONNECTED TO  ");
snprintf(line2, 17, connectedDeviceType == 1 ? "     LAPTOP     " : "     PHONE      ");
} else if (pumpFinished) {
snprintf(line1, 17, "PUMP TIME DONE! ");
snprintf(line2, 17, "Turn Off Pump!  ");
} else if (plantWarnActive && warnPlantIdx >= 0) {
snprintf(line1, 17, "SOIL NOT SUITBLE");
snprintf(line2, 17, "Chg:%s", getPlant(warnPlantIdx)->name);
} else if (screenMode == 0) {
if (soilError) {
snprintf(line1, 17, "SOIL SENSOR ERR ");
snprintf(line2, 17, "Check Probe Wire");
} else {
uint8_t selCnt = getSelectedCount();
char flag = (warnReason == 0) ? '*' : '!';
if (selCnt == 1) {
int8_t onlyIdx = getNthSelectedPlant(0);
snprintf(line1, 17, "Mst:%3d%% %c%.6s", moistPct, flag, getPlant(onlyIdx)->name);
} else if (selCnt > 1) {
snprintf(line1, 17, "Mst:%3d%% %c%dPlnts", moistPct, flag, selCnt);
} else {
snprintf(line1, 17, "Mst:%3d%%        ", moistPct);
}
if (connectedDeviceType == 1)      snprintf(line2, 17, "pH:%d.%d  [LAPTOP]", ph10 / 10, ph10 % 10);
else if (connectedDeviceType == 2) snprintf(line2, 17, "pH:%d.%d   [PHONE]", ph10 / 10, ph10 % 10);
else                               snprintf(line2, 17, "Soil pH : %d.%d   ", ph10 / 10, ph10 % 10);
}
} else if (screenMode == 1) {
if (dhtError) {
snprintf(line1, 17, "DHT11 SENSOR ERR");
snprintf(line2, 17, "Check Pin 32    ");
} else {
snprintf(line1, 17, "T:%2dC H:%2d%%     ", lastTemp, lastHum);
snprintf(line2, 17, "NextScan: %02d:%02d ", secondsUntilScan / 60, secondsUntilScan % 60);
}
} else if (screenMode == 2 || screenMode == 3) {
snprintf(line1, 17, screenMode == 2 ? "ORNAMENTAL (30) " : "FOOD CROPS (30) ");
if (soilError) {
snprintf(line2, 17, "Soil Sensor Err ");
} else if (moistPct == 0 && !browseOverride) {
snprintf(line2, 17, "Not enough water");
} else {
uint8_t idx = (screenMode == 2) ? listCursor : (30 + listCursor);
char mk = isPlantSelected(idx) ? '*' : (isPlantMatch(idx) ? '+' : ' ');
snprintf(line2, 17, "%c%d/30 %s", mk, listCursor + 1, getPlant(idx)->name);
}
} else if (screenMode == 4) {
uint8_t selCnt = getSelectedCount();
uint8_t totalTips = (selCnt > 0) ? (3 + selCnt) : 4;
if (tipCursor >= totalTips) tipCursor = 0;
uint8_t minP = 55, maxP = 78, minM = 25, maxM = 85;
int8_t minT = 14, maxT = 36;
if (selCnt > 0) {
minP = 0; maxP = 255; minM = 0; maxM = 255; minT = -40; maxT = 120;
for (uint8_t i = 0; i < TOTAL_PLANTS; i++) {
if (!isPlantSelected(i)) continue;
const Plant* p = getPlant(i);
if (p->minPh10 > minP) minP = p->minPh10;
if (p->maxPh10 < maxP) maxP = p->maxPh10;
if (p->minMoist > minM) minM = p->minMoist;
if (p->maxMoist < maxM) maxM = p->maxMoist;
if (p->minTemp > minT) minT = p->minTemp;
if (p->maxTemp < maxT) maxT = p->maxTemp;
}
}
if (tipCursor == 0) {
if (ph10 < minP)      { snprintf(line1, 17, "1/%d SOIL ACIDIC!", totalTips); snprintf(line2, 17, "Add Lime/WoodAsh"); }
else if (ph10 > maxP) { snprintf(line1, 17, "1/%d SOIL ALKALIN", totalTips); snprintf(line2, 17, "Add Gypsum/Comps"); }
else                  { snprintf(line1, 17, "1/%d pH BALANCED ", totalTips); snprintf(line2, 17, "Good For Sowing "); }
} else if (tipCursor == 1) {
if (moistPct == 0)        { snprintf(line1, 17, "2/%d PROBE DRY!  ", totalTips); snprintf(line2, 17, "Insert In Soil  "); }
else if (moistPct < minM) { snprintf(line1, 17, "2/%d SOIL IS DRY ", totalTips); snprintf(line2, 17, "Irrigate & Mulch"); }
else if (moistPct > maxM) { snprintf(line1, 17, "2/%d OVER-WET!   ", totalTips); snprintf(line2, 17, "Check FieldDrain"); }
else                      { snprintf(line1, 17, "2/%d MOISTURE OK ", totalTips); snprintf(line2, 17, "Ideal Root Water"); }
} else if (tipCursor == 2) {
if (lastTemp > maxT)      { snprintf(line1, 17, "3/%d HIGH HEAT!  ", totalTips); snprintf(line2, 17, "Water In Evening"); }
else if (lastTemp < minT) { snprintf(line1, 17, "3/%d COLD WEATHER", totalTips); snprintf(line2, 17, "Protect Seedling"); }
else                      { snprintf(line1, 17, "3/%d TEMP OPTIMAL", totalTips); snprintf(line2, 17, "Healthy Growth  "); }
} else {
if (selCnt > 0) {
int8_t pIdx = getNthSelectedPlant(tipCursor - 3);
if (pIdx >= 0) {
const Plant* p = getPlant(pIdx);
bool ok = (moistPct >= p->minMoist && moistPct <= p->maxMoist &&
ph10 >= p->minPh10 && ph10 <= p->maxPh10);
snprintf(line1, 17, "%d/%d %s", tipCursor + 1, totalTips, p->name);
snprintf(line2, 17, "%s [Hld3:Rst]", ok ? "OK" : "UNFIT");
}
} else {
snprintf(line1, 17, "4/4 INDIGENOUS  ");
snprintf(line2, 17, "Use Compost/Ash ");
}
}
} else if (screenMode == 5) {
char tb[6];
char* tBuf = tb;
if (pumpRunning) {
formatTimerDisplay(pumpRemainingSec, tBuf);
snprintf(line1, 17, "PUMP [RUNNING]  ");
snprintf(line2, 17, "%s [Btn3:Stop]", tBuf);
} else if (pumpPaused) {
formatTimerDisplay(pumpRemainingSec, tBuf);
snprintf(line1, 17, "PAUSED: %s   ", tBuf);
snprintf(line2, 17, "B2:Rst B3:Go    ");
} else {
uint8_t mins = *(pumpPresets + pumpPresetIdx);
snprintf(line1, 17, "PUMP TIMER [OFF]");
if (mins == 60)       snprintf(line2, 17, "Set: 1h [Btn3Go]");
else if (mins == 120) snprintf(line2, 17, "Set: 2h [Btn3Go]");
else                  snprintf(line2, 17, "Set:%2dm [Btn3Go]", mins);
}
}
for (uint8_t i = strlen(line1); i < 16; i++) *(line1 + i) = ' ';
for (uint8_t i = strlen(line2); i < 16; i++) *(line2 + i) = ' ';
*(line1 + 16) = '\0';
*(line2 + 16) = '\0';
if (pumpRunning && !pumpFinished && !plantWarnActive && screenMode < 5 && millis() >= deviceBannerUntilMs) {
char cb[6];
char* cBuf = cb;
formatTimerDisplay(pumpRemainingSec, cBuf);
*(line1 + 10) = ' ';
for (uint8_t i = 0; i < 5; i++) *(line1 + 11 + i) = *(cBuf + i);
}
lcd.setCursor(0, 0); lcd.print(line1);
lcd.setCursor(0, 1); lcd.print(line2);
}
void toggleSystemPower() {
systemOff = !systemOff;
if (systemOff) {
tone(BUZZER_PIN, 900, 80);
lcd.clear(); lcd.noBacklight(); lcd.noDisplay(); backlightOn = false;
} else {
tone(BUZZER_PIN, 1700, 80);
lcd.display(); lcd.backlight(); backlightOn = true; needsRedraw = true;
}
}
void dismissAllWarnings() {
if (pumpFinished) {
pumpFinished = false; pumpRunning = false; pumpPaused = false;
pumpRemainingSec = 0; lastAlarmStep = -1;
noTone(BUZZER_PIN);
lcd.backlight(); backlightOn = true;
}
if (plantWarnActive) {
plantWarnActive = false; plantWarnDismissed = true;
noTone(BUZZER_PIN);
}
}
void handleButtons() {
unsigned long now = millis();
bool r1 = digitalRead(BTN_MODE);
bool r2 = digitalRead(BTN_SCROLL);
bool r3 = digitalRead(BTN_SELECT);
if (r1 != btn1LastRaw) { btn1DebounceMs = now; btn1LastRaw = r1; }
if ((now - btn1DebounceMs) >= DEBOUNCE_MS && r1 != btn1State) {
btn1State = r1;
if (btn1State == LOW) {
btn1DownMs = now; btn1HoldUsed = false;
if (!systemOff) {
beepClick();
if (pumpFinished || plantWarnActive) {
bool wasPlantWarn = plantWarnActive;
dismissAllWarnings();
if (wasPlantWarn) { screenMode = 2; listCursor = 0; browseOverride = true; }
btn1HoldUsed = true;
needsRedraw = true;
}
}
} else if (!systemOff && !btn1HoldUsed) {
if (phDirty) {
prefs.putUChar("ph", ph10);
evaluateChosenPlantsSuitability();
phDirty = false;
}
screenMode = (screenMode + 1) % 6;
listCursor = 0;
browseOverride = false;
needsRedraw = true;
}
}
if (btn1State == LOW && !btn1HoldUsed && (now - btn1DownMs) >= 800UL) {
btn1HoldUsed = true;
toggleSystemPower();
}
if (r2 != btn2LastRaw) { btn2DebounceMs = now; btn2LastRaw = r2; }
if ((now - btn2DebounceMs) >= DEBOUNCE_MS && r2 != btn2State) {
btn2State = r2;
if (btn2State == LOW) {
btn2DownMs = now;
if (!systemOff) {
beepAction();
if (pumpFinished || plantWarnActive) {
bool wasPlantWarn = plantWarnActive;
dismissAllWarnings();
if (wasPlantWarn) { screenMode = 3; listCursor = 0; browseOverride = true; }
needsRedraw = true;
} else if (screenMode == 0) {
ph10 = (ph10 >= 90) ? 40 : ph10 + 1;
phDirty = true;
needsRedraw = true;
} else if (screenMode == 2 || screenMode == 3) {
if (moistPct == 0 && !browseOverride) browseOverride = true;
else scrollNextItem();
needsRedraw = true;
} else {
scrollNextItem();
needsRedraw = true;
}
}
} else if (phDirty && !systemOff) {
prefs.putUChar("ph", ph10);
evaluateChosenPlantsSuitability();
phDirty = false;
needsRedraw = true;
}
}
if (!systemOff && btn2State == LOW && screenMode == 0 && (now - btn2DownMs) > 550UL && (now - lastBtn2RepeatMs) > 140UL) {
lastBtn2RepeatMs = now;
tone(BUZZER_PIN, 2500, 12);
ph10 = (ph10 >= 90) ? 40 : ph10 + 1;
phDirty = true;
needsRedraw = true;
}
if (r3 != btn3LastRaw) { btn3DebounceMs = now; btn3LastRaw = r3; }
if ((now - btn3DebounceMs) >= DEBOUNCE_MS && r3 != btn3State) {
btn3State = r3;
if (btn3State == LOW) {
btn3DownMs = now; btn3HoldUsed = false;
if (!systemOff) {
if (pumpFinished || plantWarnActive) {
beepSaved();
dismissAllWarnings();
btn3HoldUsed = true;
needsRedraw = true;
} else if (screenMode == 2 || screenMode == 3) {
browseOverride = true;
toggleCurrentPlantSelection();
btn3HoldUsed = true;
} else if (screenMode == 5) {
if (!pumpRunning) {
if (!pumpPaused || pumpRemainingSec == 0) pumpRemainingSec = (uint16_t)(*(pumpPresets + pumpPresetIdx)) * 60U;
pumpRunning = true; pumpPaused = false; pumpFinished = false;
tone(BUZZER_PIN, 1200, 50); delay(60); tone(BUZZER_PIN, 1800, 80);
} else {
pumpRunning = false; pumpPaused = true;
tone(BUZZER_PIN, 1600, 50); delay(60); tone(BUZZER_PIN, 1000, 80);
}
btn3HoldUsed = true;
needsRedraw = true;
} else if (screenMode == 1) {
triggerFullSensorRescan();
btn3HoldUsed = true;
}
}
}
}
if (!systemOff && btn3State == LOW && !btn3HoldUsed && (now - btn3DownMs) >= 900UL) {
btn3HoldUsed = true;
if (getSelectedCount() > 0) resetAllPlants();
}
}
void handleRoot() {
char lt = char(60);
char gt = char(62);
char q = char(34);
String h = "";
h += lt; h += "!DOCTYPE html"; h += gt;
h += lt; h += "html"; h += gt;
h += lt; h += "head"; h += gt;
h += lt; h += "meta charset='UTF-8'"; h += gt;
h += lt; h += "meta name='viewport' content='width=device-width,initial-scale=1.0'"; h += gt;
h += lt; h += "title"; h += gt; h += "Agri Detector v10.1"; h += lt; h += "/title"; h += gt;
h += lt; h += "style"; h += gt;
h += "body{margin:0;padding:14px;background:#0f172a;color:#f8fafc;font-family:sans-serif;max-width:540px;margin:auto;}";
h += ".grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:12px 0;}";
h += ".card{background:#1e293b;padding:14px;border-radius:12px;margin-bottom:12px;}";
h += ".lbl{font-size:12px;color:#94a3b8;text-transform:uppercase;letter-spacing:0.4px;}";
h += ".val{font-size:28px;font-weight:bold;margin-top:4px;}";
h += ".warn{background:#7f1d1d;color:#fca5a5;padding:12px;border-radius:10px;margin-bottom:12px;display:none;font-weight:bold;}";
h += ".adv{background:#064e3b;border:1px solid #10b981;color:#d1fae5;padding:12px;border-radius:10px;margin-bottom:12px;font-size:13px;line-height:1.45;}";
h += ".row{display:flex;justify-content:space-between;align-items:center;gap:8px;margin-top:8px;}";
h += "button{background:#334155;color:#fff;border:none;padding:10px 12px;border-radius:8px;font-weight:bold;cursor:pointer;font-size:13px;}";
h += "button:active{transform:scale(0.97);}";
h += ".grn{background:#22c55e;color:#052e16;}.blu{background:#3b82f6;color:#fff;}.amb{background:#f59e0b;color:#1e1b4b;}.red{background:#ef4444;color:#fff;}";
h += "input{width:100%;}";
h += ".item{display:flex;justify-content:space-between;align-items:center;padding:10px;background:#0f172a;border:1px solid #334155;border-radius:8px;margin-top:6px;cursor:pointer;}";
h += ".sel{border-color:#22c55e;background:#14532d;}";
h += lt; h += "/style"; h += gt;
h += lt; h += "/head"; h += gt;
h += lt; h += "body"; h += gt;
// Header
h += lt; h += "div class='row' style='margin-top:0;'"; h += gt;
h += lt; h += "div"; h += gt;
h += lt; h += "h2 style='margin:0;color:#22c55e;'"; h += gt; h += "AGRI DETECTOR v10.1"; h += lt; h += "/h2"; h += gt;
h += lt; h += "div class='lbl' id='st'"; h += gt; h += "Syncing..."; h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "button class='red' id='pwrBtn' onclick="; h += q; h += "go('/power')"; h += q; h += gt; h += "LCD: ON"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
// Warning box
h += lt; h += "div class='warn' id='wb'"; h += gt; h += lt; h += "/div"; h += gt;
// 4 Sensor Cards
h += lt; h += "div class='grid'"; h += gt;
h += lt; h += "div class='card' style='margin:0;'"; h += gt; h += lt; h += "div class='lbl'"; h += gt; h += "Moisture"; h += lt; h += "/div"; h += gt; h += lt; h += "div class='val' id='m'"; h += gt; h += "--%"; h += lt; h += "/div"; h += gt; h += lt; h += "/div"; h += gt;
h += lt; h += "div class='card' style='margin:0;'"; h += gt; h += lt; h += "div class='lbl'"; h += gt; h += "Soil pH"; h += lt; h += "/div"; h += gt; h += lt; h += "div class='val' id='p'"; h += gt; h += "6.5"; h += lt; h += "/div"; h += gt; h += lt; h += "/div"; h += gt;
h += lt; h += "div class='card' style='margin:0;'"; h += gt; h += lt; h += "div class='lbl'"; h += gt; h += "Temp"; h += lt; h += "/div"; h += gt; h += lt; h += "div class='val' id='t'"; h += gt; h += "--C"; h += lt; h += "/div"; h += gt; h += lt; h += "/div"; h += gt;
h += lt; h += "div class='card' style='margin:0;'"; h += gt; h += lt; h += "div class='lbl'"; h += gt; h += "Humidity"; h += lt; h += "/div"; h += gt; h += lt; h += "div class='val' id='h'"; h += gt; h += "--%"; h += lt; h += "/div"; h += gt; h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
// Remote Controls Card
h += lt; h += "div class='card'"; h += gt;
h += lt; h += "div class='lbl'"; h += gt; h += "Remote Device Controls"; h += lt; h += "/div"; h += gt;
h += lt; h += "div class='row'"; h += gt;
h += lt; h += "button class='amb' style='flex:1;' onclick="; h += q; h += "go('/buzz')"; h += q; h += gt; h += "Ring Buzzer"; h += lt; h += "/button"; h += gt;
h += lt; h += "button class='blu' style='flex:1;' onclick="; h += q; h += "go('/scan')"; h += q; h += gt; h += "Rescan Sensors"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
// Soil Advice Box
h += lt; h += "div class='adv' id='advBox'"; h += gt; h += "Loading soil treatment advice..."; h += lt; h += "/div"; h += gt;
// pH Adjust Card
h += lt; h += "div class='card'"; h += gt;
h += lt; h += "div class='lbl'"; h += gt; h += "Adjust Soil pH (4.0 - 9.0)"; h += lt; h += "/div"; h += gt;
h += lt; h += "div class='row'"; h += gt;
h += lt; h += "button onclick='chgPh(-1)'"; h += gt; h += "-0.1"; h += lt; h += "/button"; h += gt;
h += lt; h += "input type='range' id='sld' min='40' max='90' value='65' onchange="; h += q; h += "go('/set?ph='+this.value)"; h += q; h += gt;
h += lt; h += "button onclick='chgPh(1)'"; h += gt; h += "+0.1"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
// Pump Timer Card
h += lt; h += "div class='card'"; h += gt;
h += lt; h += "div class='row' style='margin-top:0;'"; h += gt;
h += lt; h += "div class='lbl'"; h += gt; h += "Pump Timer"; h += lt; h += "/div"; h += gt;
h += lt; h += "div style='font-weight:bold;color:#22c55e;' id='pt'"; h += gt; h += "00:00"; h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "div class='row'"; h += gt;
h += lt; h += "button onclick="; h += q; h += "go('/pump?min=10')"; h += q; h += gt; h += "10m"; h += lt; h += "/button"; h += gt;
h += lt; h += "button onclick="; h += q; h += "go('/pump?min=25')"; h += q; h += gt; h += "25m"; h += lt; h += "/button"; h += gt;
h += lt; h += "button onclick="; h += q; h += "go('/pump?min=60')"; h += q; h += gt; h += "1h"; h += lt; h += "/button"; h += gt;
h += lt; h += "button class='grn' onclick="; h += q; h += "go('/pump?toggle=1')"; h += q; h += gt; h += "Start/Stop"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
// 60 Plants Card
h += lt; h += "div class='card'"; h += gt;
h += lt; h += "div class='row' style='margin-top:0;'"; h += gt;
h += lt; h += "div class='lbl'"; h += gt; h += "60 Crops & Plants"; h += lt; h += "/div"; h += gt;
h += lt; h += "button class='red' style='padding:5px 10px;font-size:12px;' onclick="; h += q; h += "go('/reset')"; h += q; h += gt; h += "Reset"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "div class='row'"; h += gt;
h += lt; h += "button id='b0' class='grn' style='flex:1;' onclick='tab=0;fitOnly=0;sync();'"; h += gt; h += "Ornamental (30)"; h += lt; h += "/button"; h += gt;
h += lt; h += "button id='b1' style='flex:1;' onclick='tab=1;fitOnly=0;sync();'"; h += gt; h += "Food Crops (30)"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "div class='row'"; h += gt;
h += lt; h += "button id='bf' style='width:100%;' onclick='fitOnly=fitOnly?0:1;sync();'"; h += gt; h += "Show Best Fit Only (All 60)"; h += lt; h += "/button"; h += gt;
h += lt; h += "/div"; h += gt;
h += lt; h += "div id='list'"; h += gt; h += "Loading 60 plants..."; h += lt; h += "/div"; h += gt;
h += lt; h += "/div"; h += gt;
// Safe JavaScript
h += lt; h += "script"; h += gt;
h += "var tab=0,fitOnly=0,curPh=65,busy=false;";
h += "var isMob=/Android|iPhone|iPad|iPod|Mobile/i.test(navigator.userAgent);";
h += "var devName=isMob?'Phone':'Laptop';";
h += "function go(u){var x=new XMLHttpRequest();x.open('GET',u+(u.indexOf('?')>=0?'&':'?')+'dev='+devName,true);x.onload=function(){busy=false;sync();};x.onerror=function(){busy=false;};x.send();}";
h += "function chgPh(d){var v=curPh+d;if(v<40)v=40;if(v>90)v=90;go('/set?ph='+v);}";
h += "function sync(){if(busy)return;busy=true;";
h += "var b0=document.getElementById('b0'),b1=document.getElementById('b1'),bf=document.getElementById('bf');";
h += "if(b0)b0.className=(!fitOnly&&tab===0)?'grn':'';";
h += "if(b1)b1.className=(!fitOnly&&tab===1)?'grn':'';";
h += "if(bf){bf.className=fitOnly?'blu':'';bf.innerText=fitOnly?'Showing: BEST FIT ONLY (Tap for All)':'Show Best Fit Only (Filter All 60)';}";
h += "var x=new XMLHttpRequest();x.timeout=2500;";
h += "x.open('GET','/data?tab='+tab+'&fit='+fitOnly+'&dev='+devName+'&r='+Date.now(),true);";
h += "x.onload=function(){busy=false;if(x.status!==200)return;";
h += "var lines=x.responseText.split(String.fromCharCode(10));if(lines.length<3)return;";
h += "var top=lines.at(0).split('|');";
h += "document.getElementById('st').innerText='Connected to '+devName+' (Live)';";
h += "document.getElementById('m').innerText=top.at(0)+'%';";
h += "curPh=parseInt(top.at(1));document.getElementById('p').innerText=(curPh/10).toFixed(1);document.getElementById('sld').value=curPh;";
h += "document.getElementById('t').innerText=top.at(2)+'C';document.getElementById('h').innerText=top.at(3)+'%';";
h += "document.getElementById('pt').innerText=top.at(4);";
h += "var isOff=(top.at(6)==='1');var pb=document.getElementById('pwrBtn');";
h += "pb.innerText=isOff?'LCD: OFF (Wake)':'LCD: ON (Sleep)';pb.className=isOff?'grn':'red';";
h += "var wb=document.getElementById('wb');";
h += "if(top.at(5)!==''){wb.style.display='block';wb.innerText='WARNING: Unsuitable for '+top.at(5)+'!';}else{wb.style.display='none';}";
h += "document.getElementById('advBox').innerHTML=lines.at(1);";
h += "var bh=lines.slice(2).join('');";
h += "document.getElementById('list').innerHTML=bh!==''?bh:'No exact match yet—insert probe into moist soil or adjust pH.';};";
h += "x.ontimeout=function(){busy=false;};x.onerror=function(){busy=false;};x.send();}";
h += "setInterval(sync,1100);sync();";
h += lt; h += "/script"; h += gt;
h += lt; h += "/body"; h += gt;
h += lt; h += "/html"; h += gt;
server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
server.send(200, "text/html", h);
}
void handleData() {
updateClientDevice();
uint8_t tab = server.hasArg("tab") ? server.arg("tab").toInt() : 0;
uint8_t fitOnly = server.hasArg("fit") ? server.arg("fit").toInt() : 0;
char tb[16];
char* tBuf = tb;
if (pumpRunning) snprintf(tBuf, 16, "%02d:%02d (ON)", pumpRemainingSec / 60, pumpRemainingSec % 60);
else snprintf(tBuf, 16, "%02d:%02d", pumpRemainingSec / 60, pumpRemainingSec % 60);
String out = String(moistPct) + "|" + String(ph10) + "|" + String(lastTemp) + "|" +
String(lastHum) + "|" + String(tBuf) + "|";
if (warnPlantIdx >= 0) out += String(getPlant(warnPlantIdx)->name);
out += "|" + String(systemOff ? 1 : 0) + "\n";
char q = char(34);
char lt = char(60);
char gt = char(62);
uint8_t selCnt = getSelectedCount();
uint8_t minP = 55, maxP = 78, minM = 25, maxM = 85;
int8_t minT = 14, maxT = 36;
out += lt; out += "b"; out += gt;
if (selCnt > 0) {
minP = 0; maxP = 255; minM = 0; maxM = 255; minT = -40; maxT = 120;
out += "SOIL TREATMENT FOR SELECTED (" + String(selCnt) + "): ";
uint8_t shown = 0;
for (uint8_t i = 0; i < TOTAL_PLANTS; i++) {
if (!isPlantSelected(i)) continue;
const Plant* p = getPlant(i);
if (p->minPh10 > minP) minP = p->minPh10;
if (p->maxPh10 < maxP) maxP = p->maxPh10;
if (p->minMoist > minM) minM = p->minMoist;
if (p->maxMoist < maxM) maxM = p->maxMoist;
if (p->minTemp > minT) minT = p->minTemp;
if (p->maxTemp < maxT) maxT = p->maxTemp;
if (shown > 0) out += ", ";
if (shown < 3) out += String(p->name);
shown++;
}
if (selCnt > 3) out += " +" + String(selCnt - 3) + " more";
} else {
out += "SOIL TREATMENT ADVICE (Tap plants below to customize):";
}
out += lt; out += "/b"; out += gt;
out += lt; out += "br"; out += gt;
if (minP > maxP) {
out += "- pH Conflict: Selected plants need different pH ranges. Separate into different beds.";
} else if (ph10 < minP) {
out += "- Soil Too Acidic (Target " + String(minP / 10) + "." + String(minP % 10) + "-" + String(maxP / 10) + "." + String(maxP % 10) + "): Mix agricultural lime, dolomite, or wood ash into topsoil.";
} else if (ph10 > maxP) {
out += "- Soil Too Alkaline (Target " + String(minP / 10) + "." + String(minP % 10) + "-" + String(maxP / 10) + "." + String(maxP % 10) + "): Mix agricultural gypsum, sulfur, peat moss, or aged compost.";
} else {
out += "- Soil pH Optimal (" + String(ph10 / 10) + "." + String(ph10 % 10) + "): Ideal nutrient absorption; enrich with vermicompost before sowing.";
}
out += lt; out += "br"; out += gt;
if (minM > maxM) {
out += "- Water Conflict: Selected crops need conflicting moisture levels.";
} else if (moistPct == 0) {
out += "- Probe Dry (0%): Insert probe deeper into root zone (Target " + String(minM) + "-" + String(maxM) + "%).";
} else if (moistPct < minM) {
out += "- Soil Too Dry (Target " + String(minM) + "-" + String(maxM) + "%): Irrigate deeply and apply organic straw/leaf mulch.";
} else if (moistPct > maxM) {
out += "- Over-Watered (Target " + String(minM) + "-" + String(maxM) + "%): Pause watering and improve field drainage.";
} else {
out += "- Moisture Ideal (" + String(moistPct) + "%): Healthy root hydration maintained.";
}
out += lt; out += "br"; out += gt;
if (lastTemp > maxT) {
out += "- High Heat (" + String(lastTemp) + "C): Use shade net and water early morning or evening.";
} else if (lastTemp < minT) {
out += "- Cool Weather (" + String(lastTemp) + "C): Protect young seedlings from cold night wind.";
} else {
out += "- Climate Optimal (" + String(lastTemp) + "C / " + String(lastHum) + "% RH): Favorable growth.";
}
out += "\n";
uint8_t start = fitOnly ? 0 : ((tab == 0) ? 0 : 30);
uint8_t endIdx = fitOnly ? TOTAL_PLANTS : (start + 30);
for (uint8_t i = start; i < endIdx; i++) {
const Plant* p = getPlant(i);
bool sel = isPlantSelected(i);
bool fit = isPlantMatch(i);
if (fitOnly && !fit) continue;
out += lt; out += "div class='item";
if (sel) out += " sel";
out += "' onclick="; out += q; out += "go('/toggle?idx="; out += String(i); out += "')"; out += q; out += gt;
out += lt; out += "div"; out += gt;
out += lt; out += "b"; out += gt;
if (sel) out += "* ";
out += String(p->name);
out += lt; out += "/b"; out += gt;
out += fit ? " (FIT)" : " (UNFIT)";
out += lt; out += "div class='lbl'"; out += gt;
out += (p->type == 0) ? "[Orn] M:" : "[Crop] M:";
out += String(p->minMoist) + "-" + String(p->maxMoist) + "% pH:";
out += String(p->minPh10 / 10) + "." + String(p->minPh10 % 10) + "-";
out += String(p->maxPh10 / 10) + "." + String(p->maxPh10 % 10);
out += lt; out += "/div"; out += gt;
out += lt; out += "/div"; out += gt;
out += lt; out += "div"; out += gt;
out += sel ? "ON" : "ADD";
out += lt; out += "/div"; out += gt;
out += lt; out += "/div"; out += gt;
}
server.sendHeader("Cache-Control", "no-cache");
server.send(200, "text/plain", out);
}
void handleBuzz() {
updateClientDevice();
tone(BUZZER_PIN, 1960, 120); delay(140);
tone(BUZZER_PIN, 2469, 140); delay(160);
tone(BUZZER_PIN, 2960, 220);
server.send(200, "text/plain", "OK");
}
void handlePower() {
updateClientDevice();
toggleSystemPower();
server.send(200, "text/plain", "OK");
}
void handleScan() {
updateClientDevice
();
triggerFullSensorRescan();
server.send(200, "text/plain", "OK");
}
void handleSet() {
updateClientDevice();
if (server.hasArg("ph")) {
ph10 = constrain(server.arg("ph").toInt(), 40, 90);
prefs.putUChar("ph", ph10);
plantWarnDismissed = false;
evaluateChosenPlantsSuitability();
needsRedraw = true;
}
server.send(200, "text/plain", "OK");
}
void handleToggle() {
updateClientDevice();
if (server.hasArg("idx")) {
int idx = server.arg("idx").toInt();
if (idx >= 0 && idx < TOTAL_PLANTS) {
selectedMask ^= (1ULL << idx);
prefs.putULong64("mask64", selectedMask);
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
evaluateChosenPlantsSuitability();
needsRedraw = true;
}
}
server.send(200, "text/plain", "OK");
}
void handleReset() {
updateClientDevice();
selectedMask = 0ULL;
prefs.putULong64("mask64", selectedMask);
plantWarnActive = false; plantWarnDismissed = false; warnReason = 0; warnPlantIdx = -1;
needsRedraw = true;
server.send(200, "text/plain", "OK");
}
void handlePump() {
updateClientDevice();
if (server.hasArg("min")) {
pumpRemainingSec = server.arg("min").toInt() * 60;
pumpRunning = true; pumpPaused = false; pumpFinished = false;
} else if (server.hasArg("toggle")) {
if (pumpRemainingSec == 0) pumpRemainingSec = 600;
pumpRunning = !pumpRunning;
pumpPaused = !pumpRunning;
pumpFinished = false;
}
needsRedraw = true;
server.send(200, "text/plain", "OK");
}
void setup() {
pinMode(BTN_MODE, INPUT_PULLUP);
pinMode(BTN_SCROLL, INPUT_PULLUP);
pinMode(BTN_SELECT, INPUT_PULLUP);
pinMode(BUZZER_PIN, OUTPUT);
digitalWrite(BUZZER_PIN, LOW);
prefs.begin("agridet", false);
ph10 = prefs.getUChar("ph", 65);
selectedMask = prefs.getULong64("mask64", 0ULL) & 0x0FFFFFFFFFFFFFFFULL;
Wire.begin(I2C_SDA, I2C_SCL);
lcd.init();
Wire.begin(I2C_SDA, I2C_SCL);
lcd.backlight();
backlightOn = true;
dht.begin();
playStartupSequence();
WiFi.persistent(false);
WiFi.mode(WIFI_AP);
WiFi.setSleep(false);
WiFi.softAP("AGRI-DETECTOR-v10.1", "12345678", 1, 0, 4);
WiFi.setTxPower(WIFI_POWER_19_5dBm);
delay(100);
dnsServer.start(53, "*", WiFi.softAPIP());
server.on("/", handleRoot);
server.on("/data", handleData);
server.on("/buzz", handleBuzz);
server.on("/power", handlePower);
server.on("/scan", handleScan);
server.on("/set", handleSet);
server.on("/toggle", handleToggle);
server.on("/reset", handleReset);
server.on("/pump", handlePump);
server.onNotFound(handleRoot);
server.begin();
takeSoilReading();
takeDhtReading();
evaluateChosenPlantsSuitability();
prevMoistPct = moistPct;
lastSecondTickMs = millis();
lastSoilPollMs = millis();
needsRedraw = true;
}
void loop() {
dnsServer.processNextRequest();
server.handleClient();
unsigned long now = millis();
handleButtons();
// Clear Laptop/Phone status if disconnected for > 5 seconds
if (connectedDeviceType > 0 && (now - lastClientPingMs) > 5000UL) {
connectedDeviceType = 0;
needsRedraw = true;
}
if ((now - lastSoilPollMs) >= SOIL_POLL_MS) {
lastSoilPollMs = now;
takeSoilReading();
if (moistPct != prevMoistPct) {
prevMoistPct = moistPct;
if (moistPct > 0) browseOverride = false;
evaluateChosenPlantsSuitability();
needsRedraw = true;
}
}
if ((now - lastSecondTickMs) >= 1000UL) {
lastSecondTickMs += 1000UL;
if (pumpRunning) {
if (pumpRemainingSec > 0) {
pumpRemainingSec--;
needsRedraw = true;
}
if (pumpRemainingSec == 0) {
pumpRunning = false; pumpPaused = false; pumpFinished = true;
if (systemOff) { systemOff = false; lcd.display(); }
needsRedraw = true;
}
}
if (secondsUntilScan > 0) secondsUntilScan--;
else {
takeDhtReading();
secondsUntilScan = SCAN_INTERVAL_SEC;
needsRedraw = true;
}
if (screenMode == 1 || millis() < deviceBannerUntilMs + 1000UL) needsRedraw = true;
}
if (systemOff) {
if (backlightOn) { lcd.noBacklight(); backlightOn = false; }
} else if (pumpFinished) {
uint16_t cyclePos = now % 1200UL;
bool shouldBeOn = (cyclePos < 200) || (cyclePos >= 400 && cyclePos < 600);
if (shouldBeOn != backlightOn) {
backlightOn = shouldBeOn;
if (backlightOn) lcd.backlight(); else lcd.noBacklight();
}
int8_t alarmStep = cyclePos / 200;
if (alarmStep != lastAlarmStep) {
lastAlarmStep = alarmStep;
if (alarmStep == 0) tone(BUZZER_PIN, 2200, 120);
else if (alarmStep == 2) tone(BUZZER_PIN, 2600, 120);
}
} else if (plantWarnActive) {
if ((now - lastWarnBeepMs) >= 2500UL) {
lastWarnBeepMs = now;
tone(BUZZER_PIN, 1900, 90); delay(110); tone(BUZZER_PIN, 1400, 110);
}
if (!backlightOn) { lcd.backlight(); backlightOn = true; }
} else {
lastAlarmStep = -1;
if (!backlightOn) { lcd.backlight(); backlightOn = true; }
}
if (needsRedraw && !systemOff) {
drawScreen();
needsRedraw = false;
}
}
