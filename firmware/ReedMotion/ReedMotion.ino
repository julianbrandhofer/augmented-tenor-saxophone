/**********************************************************************\
  Name: ReedMotion v1.1 (Refactored)
  Author: Julian Brandhofer
  Description:
  Send Motion-Tracking Data while Button 1 is pressed on CC1, CC2, CC3
  Send MIDI-Toggle Data on Buttons 1 - 5
\**********************************************************************/

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>
#include <Adafruit_BNO08x.h>

/**********************************************************************\
  Constants
\**********************************************************************/

// Buttons
const int NUM_BUTTONS = 5;
const uint8_t BUTTON_PINS[NUM_BUTTONS] = {5, 4, 3, 2, 6};

// Interrupt/Debounce time in ms
const unsigned long DEBOUNCE_TIME = 15;

// CC_RANGE gives the Range of Motion for Changing the CC-Signal in Degrees
const float CC1_RANGE = 25.0f;
const float CC2_RANGE = 30.0f;
const float CC3_RANGE = 40.0f;

const float DEADZONE_DEGREES = 0.1f;
const int BNO08X_RESET = -1;

/**********************************************************************\
  Variables
\**********************************************************************/

// Button Management Arrays
bool buttonStates[NUM_BUTTONS] = {false, false, false, false, false};
bool buttonChanged[NUM_BUTTONS] = {false, false, false, false, false};
unsigned long lastDebounceTime[NUM_BUTTONS] = {0, 0, 0, 0, 0};

// Toggle-Configuration
// {B1, B2, B3, B4, B5} -> true means Toggle-Mode, false means Momentary-Mode
bool isToggleButton[NUM_BUTTONS] = {false, true, true, false, false}; 
// Saves ToggleStates-+
bool toggleStates[NUM_BUTTONS] = {false, false, false, false, false};

// BNO08x Configuration
sh2_SensorId_t reportType = SH2_ARVR_STABILIZED_RV;
long reportIntervalUs = 5000;

// Motion-Tracking Utility Variables
float current_pitch_value = 0.0f;
int cc1 = 0, last_cc1_value = 0, last_sent_cc1 = -1;

float current_roll_value = 0.0f;
int cc2 = 0, last_cc2_value = 0, last_sent_cc2 = -1;

float current_yaw_value = 0.0f;
int cc3 = 0, last_cc3_value = 0, last_sent_cc3 = -1;

// State tracking for Button 1
bool prev_b1state = false;

// Pairing Mode Variables
bool pairingMode = false;
unsigned long pairingTimer = 0;
int pairingCCIndex = 1; // cycles through CC1..CC4
bool suppressAllMidi = false;
unsigned long suppressAllUntil = 0;

// Struct to store euler-angles
struct euler_t {
  float yaw;
  float pitch;
  float roll;
} ypr;

Adafruit_BNO08x bno08x(BNO08X_RESET);
sh2_SensorValue_t sensorValue;

// USB MIDI object
Adafruit_USBD_MIDI usb_midi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);

/**********************************************************************\
  Utility Functions
\**********************************************************************/

void setReports(sh2_SensorId_t reportType, long report_interval) {
  Serial.println("Setting desired reports");
  if (!bno08x.enableReport(reportType, report_interval)) {
    Serial.println("Could not enable stabilized remote vector");
  }
}

void quaternionToEuler(float qr, float qi, float qj, float qk, euler_t* ypr, bool degrees = false) {
  float sqr = sq(qr);
  float sqi = sq(qi);
  float sqj = sq(qj);
  float sqk = sq(qk);

  ypr->yaw = atan2(2.0 * (qi * qj + qk * qr), (sqi - sqj - sqk + sqr));
  ypr->pitch = asin(-2.0 * (qi * qk - qj * qr) / (sqi + sqj + sqk + sqr));
  ypr->roll = atan2(2.0 * (qj * qk + qi * qr), (-sqi - sqj + sqk + sqr));

  if (degrees) {
    ypr->yaw *= RAD_TO_DEG;
    ypr->pitch *= RAD_TO_DEG;
    ypr->roll *= RAD_TO_DEG;
  }
}

void quaternionToEulerRV(sh2_RotationVectorWAcc_t* rotational_vector, euler_t* ypr, bool degrees = false) {
  quaternionToEuler(rotational_vector->real, rotational_vector->i, rotational_vector->j, rotational_vector->k, ypr, degrees);
}

int getMIDICCValue(float sensor_data, float current_sensor_value, int last_ccX_value, float cc_range) {
  // 1. Calculate the raw angular difference
  float angle_diff = sensor_data - current_sensor_value;

  // 2. Fix the 0-360 wrap-around
  if (angle_diff > 180.0f) angle_diff -= 360.0f;
  else if (angle_diff < -180.0f) angle_diff += 360.0f;

  // 3. Apply Deadzone
  if (angle_diff > DEADZONE_DEGREES) angle_diff -= DEADZONE_DEGREES;
  else if (angle_diff < -DEADZONE_DEGREES) angle_diff += DEADZONE_DEGREES;
  else angle_diff = 0.0f;

  // 4. Map to MIDI CC using float math
  float range_half = cc_range / 2.0f;
  float cc_change = (angle_diff / range_half) * 127.0f;
  
  int new_cc_value = round(last_ccX_value + cc_change);
  return constrain(new_cc_value, 0, 127);
}

void handleNoteOn(byte channel, byte pitch, byte velocity) {}
void handleNoteOff(byte channel, byte pitch, byte velocity) {}

void updateButtons() {
  unsigned long currentMillis = millis();
  for (int i = 0; i < NUM_BUTTONS; i++) {
    bool reading = !digitalRead(BUTTON_PINS[i]); // Inverted due to INPUT_PULLUP
    
    // Check if state changed and debounce time has passed
    if (reading != buttonStates[i] && (currentMillis - lastDebounceTime[i] > DEBOUNCE_TIME)) {
      buttonStates[i] = reading;
      buttonChanged[i] = true;
      lastDebounceTime[i] = currentMillis;
    }
  }
}

/**********************************************************************\
  Setup Function
\**********************************************************************/

void setup() {
#if defined(ARDUINO_ARCH_MBED) && defined(ARDUINO_ARCH_RP2040)
  TinyUSB_Device_Init(0);
#endif

  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
  }

  usb_midi.setStringDescriptor("ReedMotion");
  MIDI.begin(MIDI_CHANNEL_OMNI);
  MIDI.setHandleNoteOn(handleNoteOn);
  MIDI.setHandleNoteOff(handleNoteOff);

  Serial.begin(115200);

  while (!TinyUSBDevice.mounted()) delay(1);

  if (!bno08x.begin_I2C()) {
    Serial.println("Failed to find BNO08x chip");
    while (1) { delay(10); }
  }

  setReports(reportType, reportIntervalUs);
  delay(100);
}

/**********************************************************************\
  Loop Function
\**********************************************************************/

void loop() {
  // Read all buttons
  updateButtons();
  
  bool b1state = buttonStates[0];
  bool b5state = buttonStates[4];

  // --- PAIRING MODE CHECK ---
  if (b1state && b5state) {
    if (!pairingMode) {
      pairingMode = true;
      suppressAllMidi = true;
      pairingTimer = millis();
      pairingCCIndex = 1;
    }
  } else if (!b1state && !b5state){
    if (pairingMode) {
      pairingMode = false;
      suppressAllUntil = millis() + 500;
      
      // FIX: Alle ausstehenden Button-Änderungen löschen!
      // Das verhindert, dass das Loslassen von B5 als CC 8 gesendet wird.
      for (int i = 0; i < NUM_BUTTONS; i++) {
        buttonChanged[i] = false;
      }
    }
  }

  // --- PAIRING MODE ACTIVE ---
  if (pairingMode) {
    if (millis() - pairingTimer >= 1000) {  // 1-second interval
      MIDI.sendControlChange(pairingCCIndex, 127, 1);
      pairingCCIndex++;
      if (pairingCCIndex > 4) pairingCCIndex = 1;
      pairingTimer = millis();
    }
    return; // Skip normal motion + button logic while pairing
  }

  // Unlock MIDI if suppression time is over (BUGFIX)
  if (suppressAllMidi && millis() > suppressAllUntil) {
    suppressAllMidi = false;
  }

  if (!suppressAllMidi) {
    
    // 1. Check Sensor Resets
    if (bno08x.wasReset()) {
      setReports(reportType, reportIntervalUs);
    }

    // 2. Handle Motion Data
    if (bno08x.getSensorEvent(&sensorValue)) {
      quaternionToEulerRV(&sensorValue.un.arvrStabilizedRV, &ypr, true);

      if (b1state) {
        cc1 = getMIDICCValue(ypr.pitch, current_pitch_value, last_cc1_value, CC1_RANGE);
        cc2 = getMIDICCValue(ypr.roll, current_roll_value, last_cc2_value, CC2_RANGE);
        cc3 = getMIDICCValue(ypr.yaw, current_yaw_value, last_cc3_value, CC3_RANGE);

        // Send only if value has changed (Anti-Spam)
        if (cc1 != last_sent_cc1) { MIDI.sendControlChange(1, cc1, 1); last_sent_cc1 = cc1; }
        if (cc2 != last_sent_cc2) { MIDI.sendControlChange(2, cc2, 1); last_sent_cc2 = cc2; }
        if (cc3 != last_sent_cc3) { MIDI.sendControlChange(3, cc3, 1); last_sent_cc3 = cc3; }
        
      } else {
        // B1 is NOT pressed: Continually update the "Zero-Point"
        current_pitch_value = ypr.pitch;
        current_roll_value = ypr.roll;
        current_yaw_value = ypr.yaw;
      }
    }

    // Detect when B1 is released to save the last CC state
    if (prev_b1state && !b1state) {
      last_cc1_value = cc1;
      last_cc2_value = cc2;
      last_cc3_value = cc3;
    }
    prev_b1state = b1state;

    // 3. MIDI Button Handling
    for (int i = 0; i < NUM_BUTTONS; i++) {
      if (buttonChanged[i]) {
        int cc_number = 4 + i; // Button 1-5 maps to CC 4-8

        // Prüfen, ob es ein Toggle-Button ist (B2 oder B3)
        if (isToggleButton[i]) {
          // Bei Toggle-Buttons reagieren wir NUR auf das Drücken (true), nicht auf das Loslassen
          if (buttonStates[i] == true) {
            toggleStates[i] = !toggleStates[i]; // Zustand umkehren (aus an wird aus, aus aus wird an)
            MIDI.sendControlChange(cc_number, toggleStates[i] ? 127 : 0, 1);
          }
        } 
        // Normaler Taster-Modus (B1, B4, B5)
        else {
          MIDI.sendControlChange(cc_number, buttonStates[i] ? 127 : 0, 1);
        }

        buttonChanged[i] = false; // Reset the flag
      }
    }
  }
}