#include <DRM1000.h>

DRM1000 drm;

void setup() {
  Serial.begin(115200);
  drm.begin(Serial2, 16, 17);

  if (!drm.initUART()) {
    Serial.println("Init failed!");
    while(1);
  }

  Serial.println("Starting scan...");
  drm.startScan(0);  // all bands
  delay(5000);

  auto results = drm.getScanResults();
  for (size_t i=0; i<results.size(); i++) {
    Serial.printf("%d: %lu Hz, mode=%d\n", i, results[i].freqHz, results[i].mode);
  }

  if (!results.empty()) {
    Serial.println("Tuning to first station...");
    drm.recallStation(0);
  }
}

void loop() {
  DRMStatus s = drm.getStatus();
  if (s.valid) {
    Serial.printf("MER=%.1f dB RSSI=%.1f dB\n", s.facMER, s.rssi);
  }
  delay(1000);
}
