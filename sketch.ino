
// ============================================================
// SMART WAREHOUSE INVENTORY SORTING AND DISTRIBUTION SYSTEM
// Wokwi adaptation
// ============================================================

// External libraries
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ------------------------------------------------------------
// 1. PIN DECLARATIONS
// ------------------------------------------------------------

// Four bay-selection buttons
const int button_bays[] = {A0, A1, A2, A3};

// 74LS138 decoder
const int demuxA = 2;
const int demuxB = 3;
const int demuxEnable = 6;

// Operational buttons
const int start_button = 4;
const int reset_button = 7;
const int stop_button = 0;  // D0 (RX)

// Servo
const int servo = 5;

// RFID readers
const int rstInput = 8;
const int sdaInput = 10;

const int rstOutput = 8;    // Both readers share RST
const int sdaOutput = 9;

// ------------------------------------------------------------
// 2. COMPONENT OBJECTS
// ------------------------------------------------------------

Servo actuator;

MFRC522 RFID_input(sdaInput, rstInput);
MFRC522 RFID_output(sdaOutput, rstOutput);

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ------------------------------------------------------------
// 3. SYSTEM STATES
// ------------------------------------------------------------

enum systemState {
  IDLE,
  BAY_ACTIVE,
  INPUT_RFID_READY,
  SERVO_ROTATING,
  OUTPUT_RFID_READY
};

systemState current_state = IDLE;

// ------------------------------------------------------------
// 4. SYSTEM VARIABLES
// ------------------------------------------------------------

int active_bay = -1;
int bay = 0;

int test_ID = 0;

String line1 = "";
String line2 = "";

bool emergencyStopped = false;

// Store the actual incoming RFID card UID
byte parcelUID[10];
byte parcelUIDSize = 0;

// ------------------------------------------------------------
// 5. SERVO VARIABLES
// ------------------------------------------------------------

int servo_pos = 0;
int servo_direction = 1;

unsigned long last_servo_update = 0;

int sweep_count = 0;
const int target_sweeps = 4;

// Fixed servo speed because the LCD occupies A4 and A5
const int servoSpeedDelay = 15;

// ------------------------------------------------------------
// 6. FUNCTION DECLARATIONS
// ------------------------------------------------------------

bool buttonPressed(int pin);

void update_LCDDisplay(String firstLine, String secondLine);

void runServoSweep(int speedInterval);

String formatID(int ID);

void resetSystem();

void abortSystem();

void emergencyShutdown();

bool verifyRFID();

// ============================================================
// 7. SETUP
// ============================================================

void setup() {

  Serial.begin(9600);

  // Initialise SPI communication
  SPI.begin();

  // Initialise LCD
  lcd.init();
  lcd.backlight();

  // Initialise RFID readers
  RFID_input.PCD_Init();
  RFID_output.PCD_Init();

  // Initialise servo
  actuator.attach(servo);
  actuator.write(0);

  // Initialise bay buttons
  for (int i = 0; i < 4; i++) {
    pinMode(button_bays[i], INPUT_PULLUP);
  }

  // Initialise operational buttons
  pinMode(start_button, INPUT_PULLUP);
  pinMode(reset_button, INPUT_PULLUP);
  pinMode(stop_button, INPUT_PULLUP);

  // Initialise decoder control pins
  pinMode(demuxA, OUTPUT);
  pinMode(demuxB, OUTPUT);
  pinMode(demuxEnable, OUTPUT);

  // Disable decoder initially
  digitalWrite(demuxEnable, LOW);

  // Initial LCD and Serial messages
  update_LCDDisplay("SYSTEM READY", "SELECT A BAY");

  Serial.println("SMART WAREHOUSE SYSTEM");
  Serial.println("------------------------------");
  Serial.println("System is ready.");
  Serial.println("Waiting for bay selection.");
}

// ============================================================
// 8. MAIN PROGRAM LOOP
// ============================================================

void loop() {

  // ----------------------------------------------------------
  // Emergency shutdown recovery
  // ----------------------------------------------------------

  if (emergencyStopped) {

    // RESET is required to restart after emergency shutdown
    if (buttonPressed(reset_button)) {

      emergencyStopped = false;

      resetSystem();

      Serial.println("Emergency reset successful.");
    }

    return;
  }

  // ----------------------------------------------------------
  // Emergency stop override
  // ----------------------------------------------------------

  if (digitalRead(stop_button) == LOW) {

    delay(50);

    if (digitalRead(stop_button) == LOW) {

      Serial.println("EMERGENCY STOP ACTIVATED!");

      emergencyShutdown();

      return;
    }
  }

  // ----------------------------------------------------------
  // RESET button: abort current process
  // ----------------------------------------------------------

  if (buttonPressed(reset_button)) {

    Serial.println("Reset button pressed.");

    abortSystem();

    return;
  }

  // ----------------------------------------------------------
  // Decoder LED selection
  // ----------------------------------------------------------

  if (active_bay != -1) {

    digitalWrite(demuxA, bitRead(active_bay, 0));
    digitalWrite(demuxB, bitRead(active_bay, 1));

    digitalWrite(demuxEnable, HIGH);

  } else {

    digitalWrite(demuxEnable, LOW);
  }

  // ----------------------------------------------------------
  // SYSTEM PROCESSING STATES
  // ----------------------------------------------------------

  switch (current_state) {

    // ========================================================
    // STATE 1: IDLE
    // Waiting for a bay selection
    // ========================================================

    case IDLE:

      for (int i = 0; i < 4; i++) {

        if (buttonPressed(button_bays[i])) {

          active_bay = i;

          bay = active_bay + 1;

          current_state = BAY_ACTIVE;

          line1 = "BAY " + String(bay) + " SELECTED";

          Serial.println(line1);

          update_LCDDisplay(line1, "PRESS START");

          break;
        }
      }

      break;

    // ========================================================
    // STATE 2: BAY ACTIVE
    // Waiting for START
    // ========================================================

    case BAY_ACTIVE:

      if (buttonPressed(start_button)) {

        current_state = INPUT_RFID_READY;

        update_LCDDisplay(
          "BAY: " + String(bay),
          "SCAN PARCEL"
        );

        Serial.println("START button pressed.");
        Serial.println("Waiting for input RFID scan.");
      }

      break;

    // ========================================================
    // STATE 3: INPUT RFID READY
    // Waiting for incoming parcel
    // ========================================================

    case INPUT_RFID_READY:

      if (RFID_input.PICC_IsNewCardPresent() &&
          RFID_input.PICC_ReadCardSerial()) {

        // Save the actual card UID
        parcelUIDSize = RFID_input.uid.size;

        for (byte i = 0; i < parcelUIDSize; i++) {

          parcelUID[i] = RFID_input.uid.uidByte[i];
        }

        // Generate a three-digit parcel reference
        test_ID = random(0, 1000);

        // Finish RFID communication
        RFID_input.PICC_HaltA();
        RFID_input.PCD_StopCrypto1();

        // Prepare servo movement
        servo_pos = 0;
        servo_direction = 1;

        sweep_count = 0;

        last_servo_update = millis();

        current_state = SERVO_ROTATING;

        String idString = formatID(test_ID);

        update_LCDDisplay(
          "BAY: " + String(bay),
          "ID: " + idString
        );

        Serial.println("Input RFID scan successful.");

        Serial.print("Parcel reference: ");
        Serial.println(idString);

        Serial.println("Parcel moving to dispatch bay.");
      }

      break;

    // ========================================================
    // STATE 4: SERVO ROTATING
    // Moving parcel towards selected bay
    // ========================================================

    case SERVO_ROTATING: {

      runServoSweep(servoSpeedDelay);

      if (sweep_count >= target_sweeps) {

        Serial.println("Servo movement completed.");

        actuator.write(0);

        current_state = OUTPUT_RFID_READY;

        update_LCDDisplay(
          "BAY: " + String(bay),
          "VERIFY PARCEL"
        );

        Serial.println("Waiting for output RFID verification.");

      }

      break;
    }

    // ========================================================
    // STATE 5: OUTPUT RFID READY
    // Verify parcel at output
    // ========================================================

    case OUTPUT_RFID_READY:

      if (RFID_output.PICC_IsNewCardPresent() &&
          RFID_output.PICC_ReadCardSerial()) {

        // Compare actual input and output RFID UIDs
        bool match = verifyRFID();

        RFID_output.PICC_HaltA();
        RFID_output.PCD_StopCrypto1();

        String idString = formatID(test_ID);

        if (match) {

          // SUCCESS PATH
          update_LCDDisplay(
            "BAY: " + String(bay),
            "ID: " + idString
          );

          delay(2000);

          Serial.println("Parcel UID verified.");
          Serial.println("ID MATCHED! Dispatch successful.");

          update_LCDDisplay(
            "BAY: " + String(bay),
            "DISPATCH SUCCESS"
          );

          delay(3000);

          resetSystem();

        } else {

          // FAILURE PATH
          update_LCDDisplay(
            "BAY: " + String(bay),
            "ID MISMATCH"
          );

          delay(2000);

          Serial.println("Parcel UID verification failed.");
          Serial.println("ID MISMATCH! Dispatch unsuccessful.");

          update_LCDDisplay(
            "BAY: " + String(bay),
            "DISPATCH FAILED"
          );

          delay(2500);

          resetSystem();
        }
      }

      break;
  }
}

// ============================================================
// 9. BUTTON DEBOUNCING
// ============================================================

bool buttonPressed(int pin) {

  if (digitalRead(pin) == LOW) {

    delay(50);

    if (digitalRead(pin) == LOW) {

      // Wait for the button to be released
      while (digitalRead(pin) == LOW) {
        delay(5);
      }

      return true;
    }
  }

  return false;
}

// ============================================================
// 10. RFID VERIFICATION
// ============================================================

bool verifyRFID() {

  if (RFID_output.uid.size != parcelUIDSize) {
    return false;
  }

  for (byte i = 0; i < parcelUIDSize; i++) {

    if (RFID_output.uid.uidByte[i] != parcelUID[i]) {

      return false;
    }
  }

  return true;
}

// ============================================================
// 11. SERVO SWEEP
// ============================================================

void runServoSweep(int speedInterval) {

  if (millis() - last_servo_update >= speedInterval) {

    last_servo_update = millis();

    servo_pos += servo_direction;

    if (servo_pos >= 180 || servo_pos <= 0) {

      servo_direction = -servo_direction;

      sweep_count++;
    }

    actuator.write(servo_pos);
  }
}

// ============================================================
// 12. PARCEL ID FORMATTING
// ============================================================

String formatID(int ID) {

  String idString = "";

  if (ID < 10) {
    idString += "00";
  }

  else if (ID < 100) {
    idString += "0";
  }

  idString += String(ID);

  return idString;
}

// ============================================================
// 13. LCD DISPLAY
// ============================================================

void update_LCDDisplay(String firstLine, String secondLine) {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(firstLine);

  lcd.setCursor(0, 1);
  lcd.print(secondLine);
}

// ============================================================
// 14. SYSTEM RESET
// ============================================================

void resetSystem() {

  Serial.println("Resetting system for next dispatch...");

  active_bay = -1;

  bay = 0;

  test_ID = 0;

  parcelUIDSize = 0;

  sweep_count = 0;

  servo_pos = 0;

  servo_direction = 1;

  actuator.write(0);

  current_state = IDLE;

  update_LCDDisplay(
    "SYSTEM BASELINE",
    "SELECT A BAY"
  );

  Serial.println("System ready for next parcel.");
}

// ============================================================
// 15. PROCESS ABORT
// ============================================================

void abortSystem() {

  Serial.println("Aborting current process...");

  update_LCDDisplay(
    "PROCESS ABORT",
    "PLEASE WAIT"
  );

  active_bay = -1;

  bay = 0;

  test_ID = 0;

  parcelUIDSize = 0;

  sweep_count = 0;

  servo_pos = 0;

  servo_direction = 1;

  actuator.write(0);

  current_state = IDLE;

  delay(2000);

  update_LCDDisplay(
    "CYCLE ABORTED",
    "SELECT A BAY"
  );

  Serial.println("Process aborted successfully.");
}

// ============================================================
// 16. EMERGENCY SHUTDOWN
// ============================================================

void emergencyShutdown() {

  Serial.println("Shutting down warehouse system...");

  active_bay = -1;

  test_ID = 0;

  parcelUIDSize = 0;

  sweep_count = 0;

  digitalWrite(demuxEnable, LOW);

  actuator.write(0);

  current_state = IDLE;

  emergencyStopped = true;

  update_LCDDisplay(
    "EMERGENCY STOP",
    "SYSTEM HALTED"
  );

  Serial.println("System halted.");
  Serial.println("Press RESET to restart.");
}
