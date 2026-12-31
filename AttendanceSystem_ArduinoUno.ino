/*
  Biometric Attendance System
  Board: Arduino Uno R3 / ATmega328P
  Sensor: UART optical fingerprint module compatible with Adafruit_Fingerprint
  RTC: DS3231
  Storage: microSD module (5V-compatible interface)

  Wiring summary:
    Fingerprint sensor TX -> Arduino D2
    Arduino D3 -> voltage divider -> fingerprint sensor RX
    Fingerprint VCC/GND -> as specified by the exact sensor module / common GND
    DS3231 SDA -> A4, SCL -> A5, VCC -> 5V, GND -> GND
    microSD CS -> D10, MOSI -> D11, MISO -> D12, SCK -> D13

  Serial commands at 115200 baud:
    E = enroll a fingerprint (then enter template ID 1..10)
    D = delete a fingerprint (then enter template ID 1..10)
    C = show template count
    T = set RTC to this sketch's compile-time date/time
    H = help

  Attendance is logged to ATTEND.CSV. One entry per fingerprint ID per day.
  Only the numeric template ID and configured display name are saved; raw
  fingerprint images/templates are not copied to the SD card by this sketch.
*/

#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <RTClib.h>
#include <SoftwareSerial.h>
#include <Adafruit_Fingerprint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define FINGER_RX_PIN 2       // Arduino receives from sensor TX
#define FINGER_TX_PIN 3       // Arduino transmits to sensor RX (use divider)
#define SD_CS_PIN 10
#define FINGER_BAUD 57600     // Change if your sensor's configured baud differs
#define LOG_FILE "ATTEND.CSV"
#define MAX_EMPLOYEE_ID 10

// Replace these sample names with your own labels. IDs must match enrollment IDs.
const char *const employeeNames[MAX_EMPLOYEE_ID + 1] = {
  "", "Employee_01", "Employee_02", "Employee_03", "Employee_04",
  "Employee_05", "Employee_06", "Employee_07", "Employee_08",
  "Employee_09", "Employee_10"
};

SoftwareSerial fingerSerial(FINGER_RX_PIN, FINGER_TX_PIN);
Adafruit_Fingerprint finger(&fingerSerial);
RTC_DS3231 rtc;

void fatalError(const __FlashStringHelper *message) {
  Serial.println(message);
  Serial.println(F("Correct the wiring/card/library issue, then reset the Arduino."));
  while (true) {
    delay(250);
  }
}

const char *employeeName(uint16_t id) {
  if (id >= 1 && id <= MAX_EMPLOYEE_ID) return employeeNames[id];
  return "Unknown";
}

void makeDateTimeStrings(const DateTime &now, char *dateBuffer, size_t dateSize,
                         char *timeBuffer, size_t timeSize) {
  snprintf(dateBuffer, dateSize, "%04u-%02u-%02u",
           (unsigned)now.year(), (unsigned)now.month(), (unsigned)now.day());
  snprintf(timeBuffer, timeSize, "%02u:%02u:%02u",
           (unsigned)now.hour(), (unsigned)now.minute(), (unsigned)now.second());
}

void createLogFileIfNeeded() {
  if (!SD.exists(LOG_FILE)) {
    File file = SD.open(LOG_FILE, FILE_WRITE);
    if (!file) fatalError(F("Could not create ATTEND.CSV on microSD."));
    file.println(F("Date,Time,FingerprintID,Name"));
    file.close();
  }
}

bool alreadyLoggedToday(uint16_t id, const char *dateText) {
  File file = SD.open(LOG_FILE, FILE_READ);
  if (!file) return false;

  char line[72];
  while (file.available()) {
    size_t length = file.readBytesUntil('\n', line, sizeof(line) - 1);
    line[length] = '\0';

    if (length < 12 || strncmp(line, dateText, 10) != 0) continue;

    char *comma1 = strchr(line, ',');
    if (comma1 == NULL) continue;
    char *comma2 = strchr(comma1 + 1, ',');
    if (comma2 == NULL) continue;

    uint16_t rowID = (uint16_t)atoi(comma2 + 1);
    if (rowID == id) {
      file.close();
      return true;
    }
  }

  file.close();
  return false;
}

void logAttendance(uint16_t id, uint16_t confidence) {
  DateTime now = rtc.now();
  char dateText[11];
  char timeText[9];
  makeDateTimeStrings(now, dateText, sizeof(dateText), timeText, sizeof(timeText));

  if (alreadyLoggedToday(id, dateText)) {
    Serial.print(F("Already marked today: ID "));
    Serial.print(id);
    Serial.print(F(" ("));
    Serial.print(employeeName(id));
    Serial.println(F(")"));
    return;
  }

  File file = SD.open(LOG_FILE, FILE_WRITE);
  if (!file) {
    Serial.println(F("ERROR: could not open ATTEND.CSV for writing."));
    return;
  }

  file.print(dateText);
  file.print(',');
  file.print(timeText);
  file.print(',');
  file.print(id);
  file.print(',');
  file.println(employeeName(id));
  file.close();

  Serial.println(F("*** ATTENDANCE RECORDED ***"));
  Serial.print(F("Name: "));
  Serial.println(employeeName(id));
  Serial.print(F("Fingerprint ID: "));
  Serial.println(id);
  Serial.print(F("Confidence: "));
  Serial.println(confidence);
  Serial.print(F("Date: "));
  Serial.println(dateText);
  Serial.print(F("Time: "));
  Serial.println(timeText);
}

bool waitForFingerImage(const __FlashStringHelper *prompt) {
  Serial.println(prompt);
  while (true) {
    uint8_t p = finger.getImage();
    if (p == FINGERPRINT_OK) return true;
    if (p != FINGERPRINT_NOFINGER) {
      Serial.print(F("Sensor image error code: "));
      Serial.println(p);
    }
    delay(100);
  }
}

void waitForFingerRemoval() {
  Serial.println(F("Remove your finger..."));
  unsigned long start = millis();
  while (millis() - start < 15000UL) {
    if (finger.getImage() == FINGERPRINT_NOFINGER) break;
    delay(100);
  }
}

uint16_t readIDFromSerial() {
  // Discard the command's line ending before waiting for the numeric ID.
  while (Serial.available()) Serial.read();

  Serial.println(F("Enter a template ID from 1 to 10, then press Send:"));
  char buffer[7];
  size_t index = 0;
  unsigned long start = millis();

  while (millis() - start < 30000UL) {
    if (!Serial.available()) {
      delay(10);
      continue;
    }

    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (index > 0) break;
    } else if (isDigit((unsigned char)c) && index < sizeof(buffer) - 1) {
      buffer[index++] = c;
    }
  }

  buffer[index] = '\0';
  return (uint16_t)atoi(buffer);
}

void enrollFingerprint(uint16_t id) {
  if (id < 1 || id > MAX_EMPLOYEE_ID) {
    Serial.println(F("Invalid ID. Use 1..10 and update employeeNames[] in the sketch."));
    return;
  }

  Serial.print(F("Enrolling "));
  Serial.print(employeeName(id));
  Serial.print(F(" at fingerprint slot "));
  Serial.println(id);

  if (!waitForFingerImage(F("Place the same finger on the sensor..."))) return;
  uint8_t p = finger.image2Tz(1);
  if (p != FINGERPRINT_OK) {
    Serial.print(F("First scan conversion failed, code: "));
    Serial.println(p);
    waitForFingerRemoval();
    return;
  }

  waitForFingerRemoval();
  if (!waitForFingerImage(F("Place the SAME finger again..."))) return;
  p = finger.image2Tz(2);
  if (p != FINGERPRINT_OK) {
    Serial.print(F("Second scan conversion failed, code: "));
    Serial.println(p);
    waitForFingerRemoval();
    return;
  }

  p = finger.createModel();
  if (p != FINGERPRINT_OK) {
    Serial.print(F("The two scans did not produce a matching model. Code: "));
    Serial.println(p);
    waitForFingerRemoval();
    return;
  }

  p = finger.storeModel(id);
  if (p == FINGERPRINT_OK) {
    Serial.println(F("SUCCESS: fingerprint template stored in sensor memory."));
  } else {
    Serial.print(F("Could not store template. Sensor code: "));
    Serial.println(p);
  }
  waitForFingerRemoval();
}

void scanForAttendance() {
  uint8_t p = finger.getImage();
  if (p == FINGERPRINT_NOFINGER) return;
  if (p != FINGERPRINT_OK) {
    Serial.print(F("Fingerprint image error: "));
    Serial.println(p);
    delay(250);
    return;
  }

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) {
    Serial.print(F("Could not extract fingerprint features. Code: "));
    Serial.println(p);
    waitForFingerRemoval();
    return;
  }

  p = finger.fingerFastSearch();
  if (p == FINGERPRINT_OK) {
    logAttendance(finger.fingerID, finger.confidence);
  } else if (p == FINGERPRINT_NOTFOUND) {
    Serial.println(F("Access/attendance denied: fingerprint not enrolled."));
  } else {
    Serial.print(F("Fingerprint search error: "));
    Serial.println(p);
  }

  waitForFingerRemoval();
}

void printHelp() {
  Serial.println(F("\nCommands:"));
  Serial.println(F("E - enroll a new fingerprint (then enter ID 1..10)"));
  Serial.println(F("D - delete a fingerprint (then enter ID 1..10)"));
  Serial.println(F("C - show number of templates stored in sensor"));
  Serial.println(F("T - set RTC to this sketch compile time"));
  Serial.println(F("H - show this help"));
  Serial.println(F("Normal operation: place an enrolled finger to record attendance."));
}

void setRTCToCompileTime() {
  rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  Serial.println(F("RTC set to the computer's date/time at sketch compilation."));
  Serial.println(F("Check that the computer clock and timezone are correct."));
}

void handleSerialCommand() {
  if (!Serial.available()) return;
  char command = (char)toupper((unsigned char)Serial.read());
  if (command == '\r' || command == '\n') return;

  switch (command) {
    case 'E': {
      uint16_t id = readIDFromSerial();
      enrollFingerprint(id);
      break;
    }
    case 'D': {
      uint16_t id = readIDFromSerial();
      if (id < 1 || id > MAX_EMPLOYEE_ID) {
        Serial.println(F("Invalid ID. Use 1..10."));
      } else if (finger.deleteModel(id) == FINGERPRINT_OK) {
        Serial.println(F("Fingerprint template deleted."));
      } else {
        Serial.println(F("Delete failed. Check the ID and sensor response."));
      }
      break;
    }
    case 'C':
      if (finger.getTemplateCount() == FINGERPRINT_OK) {
        Serial.print(F("Templates stored: "));
        Serial.println(finger.templateCount);
      } else {
        Serial.println(F("Could not read template count."));
      }
      break;
    case 'T':
      setRTCToCompileTime();
      break;
    case 'H':
      printHelp();
      break;
    default:
      Serial.println(F("Unknown command. Send H for help."));
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println(F("\n=== BIOMETRIC ATTENDANCE SYSTEM ==="));

  // RTC setup
  Wire.begin();
  if (!rtc.begin()) fatalError(F("DS3231 not detected. Check SDA=A4, SCL=A5, power and GND."));
  if (rtc.lostPower()) {
    Serial.println(F("RTC lost power; setting it to sketch compile time."));
    setRTCToCompileTime();
  }

  // SD setup
  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);
  if (!SD.begin(SD_CS_PIN)) {
    fatalError(F("microSD initialization failed. Check FAT32 card and SPI wiring."));
  }
  createLogFileIfNeeded();
  Serial.println(F("microSD ready: ATTEND.CSV"));

  // Fingerprint sensor setup
  fingerSerial.begin(FINGER_BAUD);
  finger.begin(FINGER_BAUD);
  if (!finger.verifyPassword()) {
    fatalError(F("Fingerprint sensor not responding. Check TX/RX, power, logic level and baud rate."));
  }
  Serial.println(F("Fingerprint sensor connected."));
  if (finger.getTemplateCount() == FINGERPRINT_OK) {
    Serial.print(F("Stored fingerprint templates: "));
    Serial.println(finger.templateCount);
  }

  printHelp();
  Serial.println(F("System ready. Place an enrolled finger on the sensor."));
}

void loop() {
  handleSerialCommand();
  scanForAttendance();
  delay(40);
}
