/**********************************************************************\
  Name: ReedMotion v1

  Datum:16.02.2026                  Author: Julian Brandhofer

  Description:
  Send Motion-Tracking Data while Button 1 is pressed on CC1, CC2, CC3
  Send MIDI-Toggle Data on Buttons 2 - 5

  TODO
  - add all Motion CCs
  - add interrupt Def

  Known Bugs:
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
#define B2 4  //correct
#define B3 3
#define B4 2
#define B5 6

// Interrupt time in ms
#define INTER_TIME 100

// CC_RANGE gives the Range of Motion for Changing the CC-Signal in Degrees
// Tracking always starts in the middle of this Range
#define CC1_RANGE 20
#define CC2_RANGE 20
#define CC3_RANGE 20


#define BNO08X_RESET -1

/**********************************************************************\
  Variables
\**********************************************************************/

//----------------------------------------------------------------------
// Variables required for Motion-Tracking
//----------------------------------------------------------------------

// Button States
volatile bool b1state = false;
volatile bool b2state = false;
volatile bool b3state = false;
volatile bool b4state = false;
volatile bool b5state = false;

// Set ReportType and reportIntervall
// Top frequency is about 250Hz but this report is more accurate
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

// Create a new instance of the Arduino MIDI Library,
// and attach usb_midi as the transport.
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

void handleNoteOn(byte channel, byte pitch, byte velocity) {}

void handleNoteOff(byte channel, byte pitch, byte velocity) {}


/**********************************************************************\
  Setup Function
\**********************************************************************/

void setup() {
#if defined(ARDUINO_ARCH_MBED) && defined(ARDUINO_ARCH_RP2040)
  // Manual begin() is required on core without built-in support for TinyUSB such as mbed rp2040
  TinyUSB_Device_Init(0);
#endif

  // Set the button pins as an input
  pinMode(B1, INPUT_PULLUP);
  pinMode(B2, INPUT_PULLUP);
  pinMode(B3, INPUT_PULLUP);
  pinMode(B4, INPUT_PULLUP);
  pinMode(B5, INPUT_PULLUP);

  //attach interrupts
  attachInterrupt(digitalPinToInterrupt(B1), button1interrupt, CHANGE);
  attachInterrupt(digitalPinToInterrupt(B2), button2interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B3), button3interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B4), button4interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B5), button5interrupt, FALLING);

  //MIDI-USB Setup
  usb_midi.setStringDescriptor("ReedMotion");

  // Initialize MIDI, and listen to all MIDI channels
  MIDI.begin(MIDI_CHANNEL_OMNI);

  // Attach the handleNoteOn and handleNoteOff function to the MIDI Library (required)
  MIDI.setHandleNoteOn(handleNoteOn);
  MIDI.setHandleNoteOff(handleNoteOff);

  Serial.begin(115200);

  // wait until device mounted
  while (!TinyUSBDevice.mounted()) delay(1);



  // Try to initialize!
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
  if (bno08x.wasReset()) {
    setReports(reportType, reportIntervalUs);
  }

  if (bno08x.getSensorEvent(&sensorValue)) {
    quaternionToEulerRV(&sensorValue.un.arvrStabilizedRV, &ypr, true);
    current_pitch_value = ypr.pitch;
    current_roll_value = ypr.roll;
    current_yaw_value = ypr.yaw;
  }

  while (b1state) {

    if (bno08x.getSensorEvent(&sensorValue)) {
      quaternionToEulerRV(&sensorValue.un.arvrStabilizedRV, &ypr, true);

      cc1_change = constrain(map(ypr.pitch * 10 - current_pitch_value * 10, -((CC1_RANGE / 2) * 10), (CC1_RANGE / 2) * 10, -1270, 1270), -1270, 1270);
      cc1 = constrain((last_cc1_value + (cc1_change / 10)), 0, 127);

      cc2_change = constrain(map(ypr.roll * 10 - current_roll_value * 10, -((CC2_RANGE / 2) * 10), (CC2_RANGE / 2) * 10, -1270, 1270), -1270, 1270);
      cc2 = constrain((last_cc2_value + (cc2_change / 10)), 0, 127);

      cc3_change = constrain(map(ypr.yaw * 10 - current_yaw_value * 10, -((CC3_RANGE / 2) * 10), (CC3_RANGE / 2) * 10, -1270, 1270), -1270, 1270);
      cc3 = constrain((last_cc3_value + (cc3_change / 10)), 0, 127);

      MIDI.sendControlChange(1, cc1, 1);
      MIDI.sendControlChange(2, cc2, 1);
      MIDI.sendControlChange(3, cc3, 1);
      Serial.flush();
    }
  }
  last_cc1_value = cc1;
  last_cc2_value = cc2;
  last_cc3_value = cc3;
}

/**********************************************************************\
  Interrupt Functions
\**********************************************************************/

void button1interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than INTER_TIME, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    b1state = !b1state;
  }
  last_interrupt_time = interrupt_time;
}

void button2interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than INTER_TIME, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    if (b2state == 0) {
      //send 127 on CC4
      MIDI.sendControlChange(4, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC4
      MIDI.sendControlChange(4, 0, 1);
      Serial.flush();
    }
    b2state = !b2state;
  }
  last_interrupt_time = interrupt_time;
}

void button3interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than INTER_TIME, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    if (b3state == 0) {
      //send 127 on CC5
      MIDI.sendControlChange(5, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC5
      MIDI.sendControlChange(5, 0, 1);
      Serial.flush();
    }
    b3state = !b3state;
  }
  last_interrupt_time = interrupt_time;
}

void button4interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than INTER_TIME, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    if (b4state == 0) {
      //send 127 on CC6
      MIDI.sendControlChange(6, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC6
      MIDI.sendControlChange(6, 0, 1);
      Serial.flush();
    }
    b4state = !b4state;
  }
  last_interrupt_time = interrupt_time;
}

void button5interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than INTER_TIME, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > INTER_TIME) {
    if (b5state == 0) {
      //send 127 on CC7
      MIDI.sendControlChange(7, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC7
      MIDI.sendControlChange(7, 0, 1);
      Serial.flush();
    }
    b5state = !b5state;
  }
  last_interrupt_time = interrupt_time;
}


