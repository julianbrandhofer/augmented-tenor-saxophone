/**********************************************************************\
  Name: Interrupt-Test

  Datum:16.02.2026                  Author: Julian Brandhofer

  Description:
  Reads Buttons

  Known Bugs:
\**********************************************************************/

/**********************************************************************\
Constants and Variables
\**********************************************************************/

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>

// USB MIDI object
Adafruit_USBD_MIDI usb_midi;

// Create a new instance of the Arduino MIDI Library,
// and attach usb_midi as the transport.
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);

#define B1 5
#define B2 4 //correct
#define B3 3
#define B4 2
#define B5 6

// Global volatile variable
//volatile bool b1i = false;

volatile bool b1state = false;
volatile bool b2state = false;
volatile bool b3state = false;
volatile bool b4state = false;
volatile bool b5state = false;
volatile bool b6state = false;


/*
void button1interrupt() {
  b1i = true;
}*/

void setup() {

#if defined(ARDUINO_ARCH_MBED) && defined(ARDUINO_ARCH_RP2040)
  // Manual begin() is required on core without built-in support for TinyUSB such as mbed rp2040
  TinyUSB_Device_Init(0);
#endif

  // Set the button pins as an input
  pinMode(B2, INPUT_PULLUP);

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

  // wait until device mounted
  while (!TinyUSBDevice.mounted()) delay(1);

  attachInterrupt(digitalPinToInterrupt(B1), button1interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B2), button2interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B3), button3interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B4), button4interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(B5), button5interrupt, FALLING);
}

void loop() {
}

void button1interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than 100ms, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > 100) {
    if (b1state == 0) {
      //send 127 on CC1
      MIDI.sendControlChange(1, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC1
      MIDI.sendControlChange(1, 0, 1);
      Serial.flush();
    }
    b1state = !b1state;
  }
  last_interrupt_time = interrupt_time;
}

void button2interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than 100ms, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > 100) {
    if (b2state == 0) {
      //send 127 on CC2
      MIDI.sendControlChange(2, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC2
      MIDI.sendControlChange(2, 0, 1);
      Serial.flush();
    }
    b2state = !b2state;
  }
  last_interrupt_time = interrupt_time;
}

void button3interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than 100ms, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > 100) {
    if (b3state == 0) {
      //send 127 on CC3
      MIDI.sendControlChange(3, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC3
      MIDI.sendControlChange(3, 0, 1);
      Serial.flush();
    }
    b3state = !b3state;
  }
  last_interrupt_time = interrupt_time;
}

void button4interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than 100ms, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > 100) {
    if (b4state == 0) {
      //send 127 on CC4
      MIDI.sendControlChange(4, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC4
      MIDI.sendControlChange(4, 0, 1);
      Serial.flush();
    }
    b4state = !b4state;
  }
  last_interrupt_time = interrupt_time;
}

void button5interrupt() {
  static unsigned long last_interrupt_time = 0;
  unsigned long interrupt_time = millis();
  // If interrupts come faster than 100ms, assume it's a bounce and ignore
  if (interrupt_time - last_interrupt_time > 100) {
    if (b5state == 0) {
      //send 127 on CC5
      MIDI.sendControlChange(5, 127, 1);
      Serial.flush();
    } else {
      //send 0 on CC5
      MIDI.sendControlChange(5, 0, 1);
      Serial.flush();
    }
    b5state = !b5state;
  }
  last_interrupt_time = interrupt_time;
}


void handleNoteOn(byte channel, byte pitch, byte velocity) {}

void handleNoteOff(byte channel, byte pitch, byte velocity) {}
