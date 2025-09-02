#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DRM1000.h>

// LCD at 0x27 or 0x3F. Adjust if needed.
LiquidCrystal_I2C lcd(0x27, 16, 2);

DRM1000 drm;

// Button pin
const int buttonPin = 0;   // change if needed
bool lastButtonState = HIGH;
unsigned long lastDebounce = 0;
bool showMessages = false;

// Scroll text buffer
String scrollText = "";
int scrollPos = 0;
unsigned long lastScroll = 0;

void setup() {
  Serial.begin(115200);

  // LCD setup
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("DRM1000 Init...");

  // Button setup
  pinMode(buttonPin, INPUT_PULLUP);

  // DRM1000 setup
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

  drm.setMode(DRM1000::MODE_DRM);
  drm.tuneFrequency(9950000); // 9.95 MHz
  drm.setVolume(50);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Tuned 9.95MHz");
}

void loop() {
  // --- Button check with debounce ---
  int reading = digitalRead(buttonPin);
  if (reading != lastButtonState) {
    lastDebounce = millis();
  }
  if ((millis() - lastDebounce) > 50) {
    if (lastButtonState == HIGH && reading == LOW) {
      showMessages = !showMessages;  // toggle mode
      lcd.clear();
    }
  }
  lastButtonState = reading;

  // --- Status Mode ---
  if (!showMessages) {
    DRMStatus st = drm.getStatus();
    if (st.valid) {
      Serial.printf("Mode=%d Sync=%d MER=%.1f RSSI=%.1f\n",
                    st.mode, st.drmSynced, st.facMER, st.rssi);

      lcd.setCursor(0,0);
      lcd.print("MER:");
      lcd.print(st.facMER,1);
      lcd.print(" RSSI:");
      lcd.print(st.rssi,0);

      lcd.setCursor(0,1);
      lcd.print("Mode:");
      if (st.mode == DRM1000::MODE_DRM) lcd.print("DRM ");
      else if (st.mode == DRM1000::MODE_FM_AMW) lcd.print("AMw/FM");
      else if (st.mode == DRM1000::MODE_AMN) lcd.print("AMn ");
      else lcd.print("UNK ");

      if (st.drmSynced) {
        lcd.print(" SYNC");
      } else {
        lcd.print(" ----");
      }
    }
  }

  // --- Message Mode ---
  else {
    // Check for new text
    String txt = drm.getTextMessage();
    if (txt.length() > 0) {
      Serial.println("DRM Text: " + txt);
      scrollText = txt + "   "; // pad with spaces
      scrollPos = 0;
    }

    // Scroll existing text
    if (scrollText.length() > 0 && millis() - lastScroll > 500) {
      lastScroll = millis();
      String window = scrollText.substring(scrollPos, scrollPos + 16);
      lcd.setCursor(0,0);
      lcd.print("DRM Message:");
      lcd.setCursor(0,1);
      lcd.print(window);

      scrollPos++;
      if (scrollPos > scrollText.length()) {
        scrollPos = 0;
      }
    }
  }

  delay(200);
}
