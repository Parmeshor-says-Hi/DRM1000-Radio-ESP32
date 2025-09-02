#include "DRM1000.h"

DRM1000::DRM1000() : _ser(nullptr) {}

bool DRM1000::begin(HardwareSerial &serial, int rxPin, int txPin, uint32_t baud) {
  _ser = &serial;
  _ser->begin(baud, SERIAL_8N1, rxPin, txPin);
  delay(50);
  return true;
}

void DRM1000::sendCommand(uint8_t cmd, const uint8_t* params, size_t len) {
  _ser->write(cmd);
  if (params && len > 0) {
    _ser->write(params, len);
  }
  _ser->flush();
}

bool DRM1000::readResponse(uint8_t &cmd, uint8_t &err, std::vector<uint8_t> &payload) {
  uint32_t start = millis();
  while (_ser->available() < 6) {
    if (millis() - start > 500) return false;
  }
  cmd = _ser->read();
  err = _ser->read();

  uint8_t lenBytes[4];
  for (int i=0; i<4; i++) lenBytes[i] = _ser->read();
  uint32_t length = lenBytes[0] | (lenBytes[1]<<8) | (lenBytes[2]<<16) | (lenBytes[3]<<24);

  payload.clear();
  while (payload.size() < (length - 6)) {
    if (_ser->available()) payload.push_back(_ser->read());
    if (millis() - start > 2000) break;
  }
  return true;
}

bool DRM1000::initUART() {
  sendCommand(0x7F);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return false;
  return (c == 0x7F && e == 0);
}

void DRM1000::tuneFrequency(uint32_t freqHz) {
  uint8_t buf[4] = { (uint8_t)(freqHz & 0xFF), (uint8_t)((freqHz>>8)&0xFF),
                     (uint8_t)((freqHz>>16)&0xFF), (uint8_t)((freqHz>>24)&0xFF)};
  sendCommand(0x04, buf, 4);
}

void DRM1000::setMode(uint8_t mode) {
  sendCommand(0x05, &mode, 1);
}

void DRM1000::volumeUp() { sendCommand(0x07); }
void DRM1000::volumeDown() { sendCommand(0x08); }
void DRM1000::setVolume(uint8_t level) { sendCommand(0x1E, &level, 1); }

DRMStatus DRM1000::getStatus() {
  DRMStatus st = {false,0,false,0,0};
  sendCommand(0x0A);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return st;
  if (c != 0x0A || e != 0 || p.size() < 60) return st;

  st.valid = true;
  st.mode = p[0];
  st.drmSynced = p[1];
  memcpy(&st.facMER, &p[4], 4);
  memcpy(&st.rssi,   &p[56], 4);
  return st;
}

// --- New: scanning & presets ---
void DRM1000::startScan(uint32_t band) {
  uint8_t buf[4] = { (uint8_t)(band & 0xFF), (uint8_t)((band>>8)&0xFF),
                     (uint8_t)((band>>16)&0xFF), (uint8_t)((band>>24)&0xFF)};
  sendCommand(0x1A, buf, 4);
}

std::vector<DRMStation> DRM1000::getScanResults() {
  std::vector<DRMStation> stations;
  sendCommand(0x1B);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return stations;
  if (c != 0x1B || e != 0) return stations;

  for (size_t i=0; i+4 < p.size(); i+=5) {
    uint32_t freq = p[i] | (p[i+1]<<8) | (p[i+2]<<16) | (p[i+3]<<24);
    uint8_t mode = p[i+4];
    stations.push_back({freq, mode});
  }
  return stations;
}

void DRM1000::recallStation(uint8_t index) {
  sendCommand(0x1C, &index, 1);
}

void DRM1000::storeStation(uint8_t index, uint32_t freqHz, uint8_t mode) {
  uint8_t buf[6] = {
    index,
    (uint8_t)(freqHz & 0xFF), (uint8_t)((freqHz>>8)&0xFF),
    (uint8_t)((freqHz>>16)&0xFF), (uint8_t)((freqHz>>24)&0xFF),
    mode
  };
  sendCommand(0x1D, buf, 6);
}

void DRM1000::resetModule() {
  sendCommand(0x03);
}

void DRM1000::muteAudio(bool enable) {
  uint8_t val = enable ? 1 : 0;
  sendCommand(0x06, &val, 1);
}

String DRM1000::getFirmwareInfo() {
  sendCommand(0x09);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return "";
  if (c != 0x09 || e != 0) return "";
  return String((char*)p.data());
}

String DRM1000::getTextMessage() {
  sendCommand(0x0B);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return "";
  if (c != 0x0B || e != 0) return "";
  return String((char*)p.data());
}

std::vector<uint8_t> DRM1000::getMDIData() {
  std::vector<uint8_t> data;
  sendCommand(0x0C);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return data;
  if (c != 0x0C || e != 0) return data;
  return p; // raw binary MDI data
}

String DRM1000::getTimeDate() {
  sendCommand(0x0D);
  uint8_t c,e; std::vector<uint8_t> p;
  if (!readResponse(c,e,p)) return "";
  if (c != 0x0D || e != 0 || p.size() < 7) return "";

  // Example parse: YYYY-MM-DD HH:MM:SS
  uint16_t year = p[0] | (p[1] << 8);
  uint8_t month = p[2], day = p[3];
  uint8_t hour  = p[4], minute = p[5], second = p[6];

  char buf[32];
  sprintf(buf, "%04d-%02d-%02d %02d:%02d:%02d",
          year, month, day, hour, minute, second);
  return String(buf);
}

