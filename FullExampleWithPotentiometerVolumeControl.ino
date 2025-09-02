#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DRM1000.h>

// LCD (change address if needed)
LiquidCrystal_I2C lcd(0x27, 16, 2);

DRM1000 drm;

// Pins
const int buttonMode = 0;   // Band select
const int buttonView = 2;   // Status ↔ Message
const int potPin     = 36;  // A0, volume control

bool lastModeState = HIGH;
bool lastViewState = HIGH;
unsigned long lastDebounceMode = 0;
unsigned long lastDebounceView = 0;

enum Band { BAND_DRM, BAND_MW, BAND_FM };
Band currentBand = BAND_DRM;
bool showMessages = false;

String scrollText = "";
int scrollPos = 0;
unsigned long lastScroll = 0;

// Keep last volume value to avoid flooding
int lastVolume = -1;

void setup() {
  Serial.begin(115200);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("DRM1000 Init...");

  pinMode(buttonMode, INPUT_PULLUP);
  pinMode(buttonView, INPUT_PULLUP);

  drm.begin(Serial2, 16, 17); // RX=16, TX=17
  if (!drm.initUART()) {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Init Failed!");
    Serial.println("Init failed!");
    while(1);
  }

  String fw = drm.getFirmwareInfo();
  Serial.println("Firmware: " + fw);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Firmware OK");
  lcd.setCursor(0,1);
  lcd.print(fw.substring(0,16));
  delay(2000);

  setBand(BAND_DRM); // Start in DRM
}

void loop() {
  handleButtons();
  handleVolume();

  if (!showMessages) {
    showStatus();
  } else {
    showMessagesScroll();
  }
}

void handleButtons() {
  // --- Mode button (band switching) ---
  int readingMode = digitalRead(buttonMode);
  if (readingMode != lastModeState) lastDebounceMode = millis();
  if ((millis() - lastDebounceMode) > 50) {
    if (lastModeState == HIGH && readingMode == LOW) {
      if (currentBand == BAND_DRM) currentBand = BAND_MW;
      else if (currentBand == BAND_MW) currentBand = BAND_FM;
      else currentBand = BAND_DRM;
      setBand(currentBand);
    }
  }
  lastModeState = readingMode;

  // --- View button (status / message toggle) ---
  int readingView = digitalRead(buttonView);
  if (readingView != lastViewState) lastDebounceView = millis();
  if ((millis() - lastDebounceView) > 50) {
    if (lastViewState == HIGH && readingView == LOW) {
      showMessages = !showMessages;
      lcd.clear();
    }
  }
  lastViewState = readingView;
}

void handleVolume() {
  int potValue = analogRead(potPin);       // 0–4095
  int volume = map(potValue, 0, 4095, 0, 100); // Map to 0–100

  if (abs(volume - lastVolume) > 1) { // update only if changed
    drm.setVolume(volume);
    lastVolume = volume;
    Serial.print("Volume: "); Serial.println(volume);
  }
}

void setBand(Band b) {
  lcd.clear();
  switch(b) {
    case BAND_DRM:
      drm.setMode(DRM1000::MODE_DRM);
      drm.tuneFrequency(9950000); // 9.95 MHz
      lcd.setCursor(0,0); lcd.print("Band: DRM SW");
      lcd.setCursor(0,1); lcd.print("9.95 MHz");
      break;

    case BAND_MW:
      drm.setMode(DRM1000::MODE_FM_AMW);
      drm.tuneFrequency(1000000); // 1 MHz AM
      lcd.setCursor(0,0); lcd.print("Band: MW AM");
      lcd.setCursor(0,1); lcd.print("1000 kHz");
      break;

    case BAND_FM:
      drm.setMode(DRM1000::MODE_FM_AMW);
      drm.tuneFrequency(100700000); // 100.7 MHz FM
      lcd.setCursor(0,0); lcd.print("Band: FM");
      lcd.setCursor(0,1); lcd.print("100.7 MHz");
      break;
  }
  drm.setVolume(lastVolume > 0 ? lastVolume : 50);
}

void showStatus() {
  DRMStatus st = drm.getStatus();
  if (st.valid) {
    lcd.setCursor(0,0);
    lcd.print("MER:");
    lcd.print(st.facMER,1);
    lcd.print(" RSSI:");
    lcd.print(st.rssi,0);

    lcd.setCursor(0,1);
    lcd.print("Vol:");
    lcd.print(lastVolume);
    lcd.print("% ");

    if (st.mode == DRM1000::MODE_DRM) lcd.print("DRM ");
    else if (st.mode == DRM1000::MODE_FM_AMW) lcd.print("AM/FM");
    else if (st.mode == DRM1000::MODE_AMN) lcd.print("AMn ");
    else lcd.print("UNK ");

    if (st.drmSynced) lcd.print(" SYNC");
    else lcd.print(" ----");
  }
}

void showMessagesScroll() {
  String txt = drm.getTextMessage();
  if (txt.length() > 0) {
    Serial.println("DRM Text: " + txt);
    scrollText = txt + "   ";
    scrollPos = 0;
  }

  if (scrollText.length() > 0 && millis() - lastScroll > 500) {
    lastScroll = millis();
    String window = scrollText.substring(scrollPos, scrollPos + 16);
    lcd.setCursor(0,0); lcd.print("DRM Message:");
    lcd.setCursor(0,1); lcd.print(window);
    scrollPos++;
    if (scrollPos > scrollText.length()) scrollPos = 0;
  }
}
