/**********************************************************************\
  Name: ReedMotion v1.4

  Datum: 29.04.2026                 Author: Julian Brandhofer

  Description:
  Send Motion-Tracking Data while Button 1 is pressed on CC1, CC2, CC3
  Send MIDI-Toggle Data on Buttons 1 - 5
  MIDI-Learn Mode by pressing Buttosn 1 and 5

  Known Bugs: /
\**********************************************************************/

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>
#include <Adafruit_BNO08x.h>

/**********************************************************************\
  Constants
\**********************************************************************/

//Buttons
#define B1 5
#define B2 4  
#define B3 3
#define B4 2
#define B5 6

// Interrupt time in ms
#define INTER_TIME 15

// CC_RANGE gives the Range of Motion for Changing the CC-Signal in Degrees
// Tracking always starts in the middle of this Range
#define CC1_RANGE 15
#define CC2_RANGE 30
#define CC3_RANGE 40

#define YAW_OFFSET 0
#define PITCH_OFFSET 0
#define ROLL_OFFSET -90


#define DEADZONE_DEGREES 0.1

#define BNO08X_RESET -1

/**********************************************************************\
  Variables
\**********************************************************************/

//----------------------------------------------------------------------
// Variables required for Motion-Tracking
//----------------------------------------------------------------------

// Button States (volatile because they are changed in interrupts)
volatile bool b1state = false;
volatile bool b2state = false;
volatile bool b3state = false;
volatile bool b4state = false;
volatile bool b5state = false;

// Flags to tell the main loop that a button changed its state
volatile bool b1_changed = false;
volatile bool b2_changed = false;
volatile bool b3_changed = false;
volatile bool b4_changed = false;
volatile bool b5_changed = false;

// Set ReportType and reportIntervall
sh2_SensorId_t reportType = SH2_ARVR_STABILIZED_RV;
long reportIntervalUs = 5000;

// Utility-Variables required for Motion-Tracking
float current_pitch_value;
int cc1 = 0;
int cc1_change = 0;
int last_cc1_value = 0;

float current_roll_value;
int cc2 = 0;
int cc2_change = 0;
int last_cc2_value = 0;

float current_yaw_value;
int cc3 = 0;
int cc3_change = 0;
int last_cc3_value = 0;

// Variables to prevent MIDI Spam
int last_sent_cc1 = -1;
int last_sent_cc2 = -1;
int last_sent_cc3 = -1;

// State tracking for Button 1 to detect when it's released
// Needed to know when B1 is released to save the last CC state
bool prev_b1state = false;

// Pairing Mode Variables
bool pairingMode = false;
unsigned long pairingTimer = 0;
int pairingCCIndex = 1; // cycles through CC1..CC4
bool suppressAllMidi = false;
unsigned long suppressAllUntil = 0;


// struct to store euler-angles
struct euler_t {
  float yaw;
  float pitch;
  float roll;
} ypr;

Adafruit_BNO08x bno08x(BNO08X_RESET);
sh2_SensorValue_t sensorValue;

//----------------------------------------------------------------------
// Variables required for MIDI-USB
//----------------------------------------------------------------------

// USB MIDI object
Adafruit_USBD_MIDI usb_midi;

// Create a new instance of the Arduino MIDI Library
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

int getMIDICCValue(float sensor_data, float current_sensor_value, int last_ccX_value, int CCX_RANGE){
      // 1. Calculate the raw angular difference
      float angle_diff = sensor_data - current_sensor_value;

      // 2. Fix the 0-360 wrap-around (Find the shortest path)
      if (angle_diff > 180.0) {
        angle_diff -= 360.0;
      } 
      else if (angle_diff < -180.0) {
      angle_diff += 360.0;
      }

      if (angle_diff > DEADZONE_DEGREES) {
        angle_diff -= DEADZONE_DEGREES;
      } else if (angle_diff < -DEADZONE_DEGREES) {
        angle_diff += DEADZONE_DEGREES;
      } else {
        angle_diff = 0.0; 
      }

      // 3. Map to MIDI CC (Scaling x10 for Arduino's integer map())
      int diff_x10 = angle_diff * 10;
      int range_x10 = (CCX_RANGE / 2) * 10; 

      long ccX_change = constrain(map(diff_x10, -range_x10, range_x10, -1270, 1270), -1270, 1270);
      return constrain(last_ccX_value + (ccX_change / 10), 0, 127);
}

void handleNoteOn(byte channel, byte pitch, byte velocity) {}
void handleNoteOff(byte channel, byte pitch, byte velocity) {}

/**********************************************************************\
  Interrupt Functions 
\**********************************************************************/

void button1interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    b1state = !digitalRead(B1);
    b1_changed = true; // Flag for main loop
  }
  last_interrupt_time = interrupt_time;
}

void button2interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    b2state = !digitalRead(B2);
    b2_changed = true; // Flag for main loop
  }
  last_interrupt_time = interrupt_time;
}

void button3interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    b3state = !digitalRead(B3);
    b3_changed = true;
  }
  last_interrupt_time = interrupt_time;
}

void button4interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    b4state = !digitalRead(B4);
    b4_changed = true;
  }
  last_interrupt_time = interrupt_time;
}

void button5interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    b5state = !digitalRead(B5);
    b5_changed = true;
  }
  last_interrupt_time = interrupt_time;
}

/**********************************************************************\
  Setup Function
\**********************************************************************/

void setup() {
#if defined(ARDUINO_ARCH_MBED) && defined(ARDUINO_ARCH_RP2040)
  TinyUSB_Device_Init(0);
#endif

  pinMode(B1, INPUT_PULLUP);
  pinMode(B2, INPUT_PULLUP);
  pinMode(B3, INPUT_PULLUP);
  pinMode(B4, INPUT_PULLUP);
  pinMode(B5, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(B1), button1interrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(B2), button2interrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(B3), button3interrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(B4), button4interrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(B5), button5interrupt, CHANGE);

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
  // --- PAIRING MODE CHECK ---
  if (b1state && b5state) 
  {
    if (!pairingMode) 
    {
        pairingMode = true;
        pairingTimer = millis();
        pairingCCIndex = 1;
    }
  } 
  else 
  {
    if (pairingMode) 
    {
        pairingMode = false;
        suppressAllMidi = true;
        suppressAllUntil = millis() + 500;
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

    // Skip normal motion + button logic while pairing
    return;
  }

  if(!suppressAllMidi){
    if(millis() > suppressAllUntil){

      // 1. Check Sensor Resets
      if (bno08x.wasReset()) {
        setReports(reportType, reportIntervalUs);
      }

      // 2. Handle Motion Data
      if (bno08x.getSensorEvent(&sensorValue)) {
        quaternionToEulerRV(&sensorValue.un.arvrStabilizedRV, &ypr, true);

        if (!digitalRead(B1)) {

          cc1 = getMIDICCValue(ypr.pitch, current_pitch_value, last_cc1_value, CC1_RANGE);

          cc2 = getMIDICCValue(ypr.roll, current_roll_value, last_cc2_value, CC2_RANGE);

          cc3 = getMIDICCValue(ypr.yaw, current_yaw_value, last_cc3_value, CC3_RANGE);

          // Send only if value has changed (Anti-Spam)
          if (cc1 != last_sent_cc1) { MIDI.sendControlChange(1, cc1, 1); last_sent_cc1 = cc1; }
          if (cc2 != last_sent_cc2) { MIDI.sendControlChange(2, cc2, 1); last_sent_cc2 = cc2; }
          if (cc3 != last_sent_cc3) { MIDI.sendControlChange(3, cc3, 1); last_sent_cc3 = cc3; }
          
          // Flush only occasionally, TinyUSB usually handles this well in the background
          Serial.flush(); 
          
        } else {
          // B1 is NOT pressed: Continually update the "Zero-Point"
          current_pitch_value = ypr.pitch;
          current_roll_value = ypr.roll;
          current_yaw_value = ypr.yaw;
        }
      }

    // Detect when B1 is released to save the last CC state
    if (prev_b1state == true && b1state == false) {
      last_cc1_value = cc1;
      last_cc2_value = cc2;
      last_cc3_value = cc3;
    }
    prev_b1state = b1state;


    // 3. MIDI Button Handeling (using Flags from ISRs)

    if (b1_changed) {
      MIDI.sendControlChange(4, b1state ? 127 : 0, 1);
      b1_changed = false;
      }
      if (b2_changed) {
        MIDI.sendControlChange(5, b2state ? 127 : 0, 1);
        b2_changed = false;
      }
      if (b3_changed) {
        MIDI.sendControlChange(6, b3state ? 127 : 0, 1);
        b3_changed = false;
      }
      if (b4_changed) {
        MIDI.sendControlChange(7, b4state ? 127 : 0, 1);
        b4_changed = false;
      }
      if (b5_changed) {
        MIDI.sendControlChange(8, b5state ? 127 : 0, 1);
        b5_changed = false;
      }
    }
  }
}