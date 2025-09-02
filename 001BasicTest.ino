#include <DRM1000.h>

DRM1000 drm;

void setup() {
  Serial.begin(115200);
  drm.begin(Serial2, 16, 17);   // ESP32 RX=16, TX=17

  if (drm.initUART()) {
    Serial.println("DRM1000 UART OK");
    drm.setMode(DRM1000::MODE_DRM);
    drm.tuneFrequency(9950000); // 9.95 MHz
  } else {
    Serial.println("UART init failed!");
  }
}

void loop() {
  DRMStatus s = drm.getStatus();
  if (s.valid) {
    Serial.printf("Mode=%d, Sync=%d, MER=%.1f dB, RSSI=%.1f dB\n",
                  s.mode, s.drmSynced, s.facMER, s.rssi);
  } else {
    Serial.println("Status read failed.");
  }
  delay(1000);
}
