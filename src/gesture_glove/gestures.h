#pragma once
#include <Arduino.h>

// Bit order of the pattern: bit0 = thumb, bit1 = index, bit2 = middle,
// bit3 = ring, bit4 = pinky.  1 = finger BENT, 0 = finger STRAIGHT.
// Written as 0b P R M I T  (pinky first) so it reads like the hand from the pinky side.
//
// Mode A = hand held level (fingers pointing forward)
// Mode B = hand tilted up (fingers pointing upward)
// Track numbers: Mode A -> 0001..0008.mp3, Mode B -> 0009..0016.mp3 (in /mp3 on the SD card)
// Keep the phrase order in sync with tools/generate_audio.py

struct Gesture {
  uint8_t pattern;
  const char* phraseA;
  const char* phraseB;
};

const Gesture GESTURES[] = {
  { 0b00000, "Hello",         "Goodbye"        },  // open hand
  { 0b11111, "Yes",           "No"             },  // fist
  { 0b11110, "Good",          "Not good"       },  // thumb out, others bent
  { 0b11001, "Thank you",     "Please"         },  // index + middle straight
  { 0b11101, "I need help",   "Stop"           },  // index only straight
  { 0b01110, "Water",         "Food"           },  // thumb + pinky straight
  { 0b11100, "Washroom",      "Medicine"       },  // thumb + index straight (L shape)
  { 0b01100, "I love you",    "Call my family" },  // thumb + index + pinky straight
};

const int GESTURE_COUNT = sizeof(GESTURES) / sizeof(GESTURES[0]);
