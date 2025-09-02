#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DRM1000.h>

// Create LCD object: address 0x27 or 0x3F depending on module
LiquidCrystal_I2C lcd(0x27, 16, 2);  

DRM1000 drm;

void setup() {
  Serial.begin(115200);

  // LCD setup
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("DRM1000 Init...");

  // DRM1000 setup
  drm.begin(Serial2, 16, 17);   // RX=16, TX=17
  if (!drm.initUART()) {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Init Failed!");
    Serial.println("Init failed!");
    while(1); // stop here
  }

  String fw = drm.getFirmwareInfo();
  Serial.println("Firmware: " + fw);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Firmware OK");
  lcd.setCursor(0,1);
  lcd.print(fw.substring(0,16)); // trim to 16 chars

  delay(2000);

  // Example tune
  drm.setMode(DRM1000::MODE_DRM);
  drm.tuneFrequency(9950000); // 9.95 MHz
  drm.setVolume(50);

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Tuned 9.95MHz");
}

void loop() {
  DRMStatus st = drm.getStatus();
  
  if (st.valid) {
    Serial.printf("Mode=%d Sync=%d MER=%.1f RSSI=%.1f\n",
                  st.mode, st.drmSynced, st.facMER, st.rssi);

    // Display on LCD
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("MER:");
    lcd.print(st.facMER,1);
    lcd.print(" RSSI:");
    lcd.print(st.rssi,0);

    lcd.setCursor(0,1);
    lcd.print("Mode:");
    if (st.mode == DRM1000::MODE_DRM) lcd.print("DRM");
    else if (st.mode == DRM1000::MODE_FM_AMW) lcd.print("AMw/FM");
    else if (st.mode == DRM1000::MODE_AMN) lcd.print("AMn");
    else lcd.print("UNK");

    if (st.drmSynced) {
      lcd.print(" SYNC");
    } else {
      lcd.print(" ----");
    }
  }

  delay(2000);
}
