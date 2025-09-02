#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DRM1000.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
DRM1000 drm;

// Buttons
const int buttonMode  = 0;   // Band select
const int buttonView  = 2;   // Status / Messages
const int buttonScan  = 4;   // Start band scan
const int buttonNext  = 5;   // Next station
const int buttonPrev  = 18;  // Previous station

// Potentiometer
const int potPin = 36;  // A0 volume control

// Debounce
bool lastMode=HIGH,lastView=HIGH,lastScan=HIGH,lastNext=HIGH,lastPrev=HIGH;
unsigned long lastDebounceMode=0,lastDebounceView=0,lastDebounceScan=0,lastDebounceNext=0,lastDebouncePrev=0;

enum Band { BAND_DRM, BAND_MW, BAND_FM };
Band currentBand = BAND_DRM;
bool showMessages = false;
int lastVolume = -1;

// Scan results
std::vector<DRMStation> stationList;
int stationIndex = -1;

String scrollText="";
int scrollPos=0;
unsigned long lastScroll=0;

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("DRM1000 Init...");

  pinMode(buttonMode, INPUT_PULLUP);
  pinMode(buttonView, INPUT_PULLUP);
  pinMode(buttonScan, INPUT_PULLUP);
  pinMode(buttonNext, INPUT_PULLUP);
  pinMode(buttonPrev, INPUT_PULLUP);

  drm.begin(Serial2, 16, 17);
  if (!drm.initUART()) {
    lcd.clear();
    lcd.print("Init Failed!");
    while(1);
  }

  lcd.clear();
  lcd.print("Init OK");
  delay(1000);
  setBand(BAND_DRM);
}

void loop() {
  handleButtons();
  handleVolume();

  if (!showMessages) showStatus();
  else showMessagesScroll();
}

// ------------------- BUTTONS -------------------
void handleButtons() {
  checkButton(buttonMode,lastMode,lastDebounceMode,[](){
    // Cycle band
    if (currentBand == BAND_DRM) currentBand = BAND_MW;
    else if (currentBand == BAND_MW) currentBand = BAND_FM;
    else currentBand = BAND_DRM;
    setBand(currentBand);
  });

  checkButton(buttonView,lastView,lastDebounceView,[](){
    showMessages=!showMessages;
    lcd.clear();
  });

  checkButton(buttonScan,lastScan,lastDebounceScan,[](){
    startBandScan();
  });

  checkButton(buttonNext,lastNext,lastDebounceNext,[](){
    if (!stationList.empty()) {
      stationIndex++;
      if (stationIndex >= (int)stationList.size()) stationIndex=0;
      tuneToStation(stationIndex);
    }
  });

  checkButton(buttonPrev,lastPrev,lastDebouncePrev,[](){
    if (!stationList.empty()) {
      stationIndex--;
      if (stationIndex < 0) stationIndex = stationList.size()-1;
      tuneToStation(stationIndex);
    }
  });
}

void checkButton(int pin,bool &lastState,unsigned long &lastDebounce,std::function<void()> onPress){
  int reading = digitalRead(pin);
  if (reading != lastState) lastDebounce = millis();
  if ((millis()-lastDebounce)>50) {
    if (lastState==HIGH && reading==LOW) onPress();
  }
  lastState=reading;
}

// ------------------- SCAN -------------------

void startBandScan() {
  if (currentBand == 0) {  
    lcd.clear();
    lcd.print("Scanning DRM...");
    drm.startScan(1);   // DRM band
  } 
  else if (currentBand == 1) {  
    lcd.clear();
    lcd.print("Scanning MW...");
    drm.startScan(2);   // MW band
  } 
  else if (currentBand == 2) {  
    lcd.clear();
    lcd.print("Scanning FM...");
    drm.startScan(3);   // FM band
  }
}




void tuneToStation(int idx) {
  if (idx < 0 || idx >= (int)stationList.size()) return;
  DRMStation st = stationList[idx];
  drm.tuneFrequency(st.freqHz);
  
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Tuned:");
  lcd.setCursor(0,1);
  
  // If service label available, show it
  #ifdef HAS_SERVICE_LABEL
    lcd.print(st.serviceLabel);
  #else
    lcd.print(String(st.freqHz/1000) + " kHz");
  #endif
}


// ------------------- BAND -------------------
void setBand(Band b) {
  lcd.clear();
  switch(b) {
    case BAND_DRM:
      drm.setMode(DRM1000::MODE_DRM);
      lcd.print("Band: DRM");
      break;
    case BAND_MW:
      drm.setMode(DRM1000::MODE_FM_AMW);
      lcd.print("Band: MW AM");
      break;
    case BAND_FM:
      drm.setMode(DRM1000::MODE_FM_AMW);
      lcd.print("Band: FM");
      break;
  }
  stationList.clear();
  stationIndex=-1;
}

// ------------------- VOLUME -------------------
void handleVolume() {
  int potValue = analogRead(potPin);
  int volume = map(potValue,0,4095,0,100);
  if (abs(volume-lastVolume)>1) {
    drm.setVolume(volume);
    lastVolume=volume;
  }
}

// ------------------- DISPLAY -------------------
void showStatus() {
  DRMStatus st=drm.getStatus();
  if (st.valid) {
    lcd.setCursor(0,0);
    lcd.print("RSSI:");
    lcd.print(st.rssi,0);
    lcd.print(" V:");
    lcd.print(lastVolume);

    lcd.setCursor(0,1);
    if (st.mode==DRM1000::MODE_DRM) lcd.print("DRM ");
    else if (st.mode==DRM1000::MODE_FM_AMW) lcd.print("AM/FM ");
    else lcd.print("Other ");
    if (st.drmSynced) lcd.print("SYNC");
    else lcd.print("----");
  }
}

void showMessagesScroll() {
  String txt=drm.getTextMessage();
  if (txt.length()>0) {
    scrollText=txt+"   ";
    scrollPos=0;
  }
  if (scrollText.length()>0 && millis()-lastScroll>500) {
    lastScroll=millis();
    String window=scrollText.substring(scrollPos,scrollPos+16);
    lcd.setCursor(0,0); lcd.print("Message:");
    lcd.setCursor(0,1); lcd.print(window);
    scrollPos++;
    if (scrollPos>scrollText.length()) scrollPos=0;
  }
}
