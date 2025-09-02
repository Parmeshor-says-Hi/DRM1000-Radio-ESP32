#include <DRM1000.h>

DRM1000 drm;

void setup() {
  Serial.begin(115200);
  drm.begin(Serial2, 16, 17);

  if (!drm.initUART()) {
    Serial.println("Init failed!");
    return;
  }

  Serial.println("Firmware: " + drm.getFirmwareInfo());
  drm.resetModule();
  drm.setMode(DRM1000::MODE_DRM);
  drm.tuneFrequency(9950000);

  Serial.println("Waiting for sync...");
}

void loop() {
  DRMStatus st = drm.getStatus();
  if (st.valid) {
    Serial.printf("MER=%.1f dB RSSI=%.1f\n", st.facMER, st.rssi);
  }

  String txt = drm.getTextMessage();
  if (txt.length()) {
    Serial.println("Text service: " + txt);
  }

  String time = drm.getTimeDate();
  if (time.length()) {
    Serial.println("Broadcast time: " + time);
  }

  delay(2000);
}
