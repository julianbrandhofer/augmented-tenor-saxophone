/**********************************************************************\
  Name: Interrupt-Motion-Track-Test

  Datum:16.02.2026                  Author: Julian Brandhofer

  Description:
  Send MIDI-Data based on Pitch when Button2 is pressed

  Known Bugs:
\**********************************************************************/

/**********************************************************************\
Constants and Variables
\**********************************************************************/

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>
#include <Adafruit_BNO08x.h>

#define BNO08X_RESET -1

#define PITCH_RANGE 20


struct euler_t {
  float yaw;
  float pitch;
  float roll;
} ypr;

float current_pitch_value;
int cc1 = 0;
int cc1_change = 0;
int last_cc1_value = 0;

Adafruit_BNO08x bno08x(BNO08X_RESET);
sh2_SensorValue_t sensorValue;

// Top frequency is about 250Hz but this report is more accurate
sh2_SensorId_t reportType = SH2_ARVR_STABILIZED_RV;
long reportIntervalUs = 5000;


void setReports(sh2_SensorId_t reportType, long report_interval) {
  Serial.println("Setting desired reports");
  if (!bno08x.enableReport(reportType, report_interval)) {
    Serial.println("Could not enable stabilized remote vector");
  }
}

// USB MIDI object
Adafruit_USBD_MIDI usb_midi;

// Create a new instance of the Arduino MIDI Library,
// and attach usb_midi as the transport.
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);

#define B2 4  //correct

// Global volatile variable
volatile bool b2state = false;


void setup() {

#if defined(ARDUINO_ARCH_MBED) && defined(ARDUINO_ARCH_RP2040)
  // Manual begin() is required on core without built-in support for TinyUSB such as mbed rp2040
  TinyUSB_Device_Init(0);
#endif

  // Set the button pins as an input
  pinMode(B2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(B2), button2interrupt, CHANGE);

  usb_midi.setStringDescriptor("ReedMotion");

  // Initialize MIDI, and listen to all MIDI channels
  // This will also call usb_midi's begin()
  MIDI.begin(MIDI_CHANNEL_OMNI);

  // Attach the handleNoteOn function to the MIDI Library. It will
  // be called whenever the Bluefruit receives MIDI Note On messages.
  MIDI.setHandleNoteOn(handleNoteOn);

  // Do the same for MIDI Note Off messages.
  MIDI.setHandleNoteOff(handleNoteOff);

  Serial.begin(115200);
  //while (!Serial) delay(10);  // will pause until serial console opens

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


void loop() {
  if (bno08x.wasReset()) {
    setReports(reportType, reportIntervalUs);
  }

  if (bno08x.getSensorEvent(&sensorValue)) {
    quaternionToEulerRV(&sensorValue.un.arvrStabilizedRV, &ypr, true);
    current_pitch_value = ypr.pitch;
  }

  while (b2state) {

    if (bno08x.getSensorEvent(&sensorValue)) {
      quaternionToEulerRV(&sensorValue.un.arvrStabilizedRV, &ypr, true);
    }
    cc1_change = constrain(map(ypr.pitch * 10 - current_pitch_value * 10, -((PITCH_RANGE / 2) * 10), (PITCH_RANGE / 2) * 10, -1270, 1270), -1270, 1270);
    cc1 = constrain((last_cc1_value + (cc1_change / 10)), 0, 127);

    MIDI.sendControlChange(1, cc1, 1);
    Serial.flush();
  }
  last_cc1_value = cc1;
}



void button2interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than 100ms, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > 100) {
    b2state = !b2state;
  }
  last_interrupt_time = interrupt_time;
}

void handleNoteOn(byte channel, byte pitch, byte velocity) {}

void handleNoteOff(byte channel, byte pitch, byte velocity) {}
