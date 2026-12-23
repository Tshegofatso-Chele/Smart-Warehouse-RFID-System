# Smart Warehouse RFID Dispatch and Verification System

An Arduino-based smart warehouse prototype designed to demonstrate parcel dispatch management, RFID authentication and automated bay selection.

## Project Overview

The Smart Warehouse system is an embedded systems project developed using an Arduino Uno. It simulates a warehouse dispatch process in which parcels are assigned to dispatch bays and verified using RFID technology before being released.

The system demonstrates how hardware components and software logic can work together to improve parcel identification, dispatch control and verification.

## Key Features

- **Four dispatch bays:** Allows the selection of one of four dispatch bays.
- **Bay selection:** Uses individual buttons to select the required dispatch bay.
- **RFID authentication:** Uses separate input and output RFID readers to identify and verify parcels.
- **Parcel verification:** Checks whether the RFID card scanned at the output matches the parcel scanned at the input.
- **Servo-controlled gate:** Simulates the opening and closing of a dispatch gate.
- **LCD interface:** Displays system status, instructions and verification results.
- **Speed adjustment:** Uses a potentiometer to adjust servo movement speed.
- **Start, stop and reset controls:** Provides basic operational control of the system.

## How the System Works

1. The system starts and displays its ready status.
2. The operator selects one of the four dispatch bays.
3. The selected bay is activated.
4. The operator scans a parcel using the input RFID reader.
5. The system reads the RFID UID and generates a parcel reference.
6. The servo-controlled gate simulates the parcel movement process.
7. At the output stage, the parcel is scanned again.
8. The system compares the input and output RFID identifiers.
9. If the identifiers match, dispatch is successful. If they do not match, the system displays a verification failure.

## Hardware Components

| Component | Purpose |
|---|---|
| Arduino Uno | Main controller |
| RC522 RFID readers (2) | Input and output parcel identification |
| 16x2 I2C LCD | Displays system messages |
| Servo motor | Simulates the dispatch gate |
| Push buttons | Bay selection and system controls |
| Potentiometer | Adjusts servo movement speed |
| Demultiplexer | Supports dispatch bay selection |
| LEDs | Indicate selected bay and system status |
| Breadboard and jumper wires | Circuit connections |

## Software and Libraries

- C++ (Arduino programming)
- Arduino IDE
- Wokwi simulation
- SPI library
- MFRC522 RFID library
- Servo library
- Wire library
- LiquidCrystal_I2C library

## Circuit Configuration

The project uses an Arduino Uno connected to two RC522 RFID readers, an LCD, a servo motor, push buttons, LEDs and a demultiplexer.

### Main Pin Assignments

| Component | Arduino Pin |
|---|---|
| Input RFID SDA/SS | D10 |
| Input RFID RST | D8 |
| Output RFID SDA/SS | D9 |
| Output RFID RST | D7 |
| Servo motor | D4 |
| Demultiplexer A | D2 |
| Demultiplexer B | D3 |
| Demultiplexer Enable | D6 |
| Reset button | D5 |
| Stop control | D1 |
| Potentiometer | A4 |
| Start button | A5 |
| Bay selection buttons | A0–A3 |

Refer to `diagram.json` for the complete circuit configuration.

## Project Files

- `sketch.ino` — Arduino source code and system logic.
- `diagram.json` — Wokwi circuit configuration.
- `libraries.txt` — External libraries required for simulation.

## Testing and Verification

The system was tested using different RFID identifiers to demonstrate successful and unsuccessful parcel verification.

Two scenarios were demonstrated:

**Successful dispatch**
- A parcel is scanned at the input.
- The same RFID card is scanned at the output.
- The system confirms that the identifiers match.
- A successful dispatch message is displayed.

**Failed dispatch**
- A parcel is scanned at the input.
- A different RFID card is scanned at the output.
- The system detects the mismatch.
- A failed dispatch message is displayed.

## System Limitations

The project is a functional educational prototype and has several limitations:

- The servo motor and LEDs simulate industrial conveyor and sorting equipment.
- Parcel references are generated as three-digit values and are not connected to a central parcel database.
- Verification relies on matching RFID identifiers rather than validating parcel information against an external database.
- Data is not permanently stored and is lost when the system is powered off.

## Potential Improvements

Future development could include:

- Integrating a database to store parcel records and RFID identifiers.
- Implementing destination-based parcel routing.
- Introducing industrial conveyor systems and position sensors.
- Adding network connectivity and dispatch activity logging.
- Improving data persistence and operational monitoring.

## Skills Demonstrated

- Embedded systems development.
- C++ programming.
- Arduino hardware interfacing.
- RFID communication and authentication.
- Digital input and output handling.
- Servo motor control.
- LCD interfacing.
- Circuit design and simulation.
- System testing and debugging.
- Hardware and software integration.

## Developer

**Tshegofatso Chele**

Developed as an academic engineering project to explore the integration of embedded programming, RFID technology and automated warehouse dispatch processes.
