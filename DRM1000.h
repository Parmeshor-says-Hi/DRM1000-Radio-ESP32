#ifndef DRM1000_H
#define DRM1000_H

#include <Arduino.h>
#include <vector>   // needed for std::vector

struct DRMStatus {
  bool valid;
  uint8_t mode;        // 0=DRM, 1=AMw, 2=AMn, 3=FM
  bool drmSynced;
  float facMER;
  float rssi;
};

// ---- NEW struct for scan results ----
struct DRMStation {
  uint32_t freqHz;
  uint8_t mode;
};

class DRM1000 {
public:
  static const uint8_t MODE_DRM     = 0;
  static const uint8_t MODE_FM_AMW  = 1;
  static const uint8_t MODE_AMN     = 2;

  DRM1000();
  bool begin(HardwareSerial &serial, int rxPin, int txPin, uint32_t baud = 921600);
  bool initUART();

  // Control
  void tuneFrequency(uint32_t freqHz);
  void setMode(uint8_t mode);
  void volumeUp();
  void volumeDown();
  void setVolume(uint8_t level);
  
  // Extra controls
  void resetModule();
  void muteAudio(bool enable);

  // Info
  String getFirmwareInfo();
  String getTextMessage();
  std::vector<uint8_t> getMDIData();
  String getTimeDate();


  // Status
  DRMStatus getStatus();

  // ---- NEW scanning & presets ----
  void startScan(uint32_t band = 0);              // 0 = all bands
  std::vector<DRMStation> getScanResults();
  void recallStation(uint8_t index);
  void storeStation(uint8_t index, uint32_t freqHz, uint8_t mode);

private:
  HardwareSerial* _ser;
  void sendCommand(uint8_t cmd, const uint8_t* params = nullptr, size_t len = 0);
  bool readResponse(uint8_t &cmd, uint8_t &err, std::vector<uint8_t> &payload);
};

#endif
