# Biometric-Attendance-System
A biometric attendance system using fingerprint or facial recognition with data logging
Biometric Attendance System (Arduino Uno)
A fingerprint-based attendance logger built with an Arduino Uno, a UART optical fingerprint module, a DS3231 RTC and a microSD card.
Project outcomes
·	Enroll fingerprint templates into the fingerprint module.
·	Match a presented finger against enrolled templates.
·	Read date and time from the RTC.
·	Append attendance to `ATTEND.CSV` on microSD.
·	Prevent a second attendance record for the same fingerprint ID on the same date.
Hardware
·	Arduino Uno R3
·	UART optical fingerprint sensor compatible with Adafruit_Fingerprint (e.g. a compatible R307/AS608 module; verify exact model/protocol)
·	DS3231 RTC module with appropriate backup cell
·	5V-compatible microSD breakout with level shifting and a FAT32 card
·	1kΩ and 2kΩ resistors for a UART voltage divider
·	Breadboard and jumper wires
Wiring
Module	Pin	Arduino Uno
Fingerprint	TX	D2
Fingerprint	RX	D3 through 1kΩ/2kΩ divider
Fingerprint	VCC	Per sensor's exact supply specification
Fingerprint	GND	GND
DS3231	SDA	A4
DS3231	SCL	A5
DS3231	VCC	5V (for typical DS3231 breakout)
DS3231	GND	GND
microSD	CS	D10
microSD	MOSI/DI	D11
microSD	MISO/DO	D12
microSD	SCK	D13
microSD	VCC	5V only for a 5V-compatible module
microSD	GND	GND
All grounds must be common. Do not connect a bare 3.3V microSD socket directly to 5V logic. Use a level-shifted breakout. Verify the fingerprint board's supply and logic voltage before powering it. The D3-to-sensor-RX divider uses 1kΩ from D3 to the signal node and 2kΩ from the node to GND, giving approximately 3.3V from a 5V logic HIGH.
Arduino IDE setup
1.	Install Arduino IDE 2.
2.	Select Arduino Uno and the correct serial port.
3.	Install Adafruit Fingerprint Sensor Library.
4.	Install RTClib by Adafruit.
5.	Use the built-in SD, SPI, Wire and SoftwareSerial libraries.
6.	Open `AttendanceSystem\_ArduinoUno.ino`.
7.	Edit `employeeNames\[]` to match your assigned IDs.
8.	Upload at the board's default settings.
9.	Open Serial Monitor at 115200 baud.
Serial commands
·	`E`: enroll a fingerprint; enter a template ID from 1 to 10 when prompted.
·	`D`: delete a fingerprint; enter a template ID from 1 to 10.
·	`C`: show the number of templates in the sensor.
·	`T`: set the RTC to the date/time at which the sketch was compiled.
·	`H`: show help.
The fingerprint module's templates remain in its internal memory. This program logs the numeric template ID and mapped employee label; it does not export raw fingerprint images or templates to the SD card.
Attendance storage
The program creates `ATTEND.CSV` with columns:
`Date,Time,FingerprintID,Name`
It prevents more than one attendance entry per fingerprint ID per calendar date. The clock is maintained by the RTC; set the computer clock/time zone before compiling, or send `T` after compilation to set the RTC from the compile timestamp.
Wokwi simulation
In Wokwi:
·	D2 button represents simulated fingerprint ID 1.
·	D3 button represents simulated fingerprint ID 2.
·	D4 button represents simulated fingerprint ID 3.
·	DS1307 stands in for DS3231 in the simulator.
·	The virtual microSD stores the CSV data.
This simulation validates the RTC + SD + attendance flow only. It does not simulate fingerprint capture or biometric matching. The physical UART sensor sketch is required to demonstrate real biometrics.
Test plan
Test	Input	Expected result
Sensor initialization	Power on	Sensor responds and template count is shown
Enroll user	`E`, then ID, same finger twice	Template stored
Valid match	Enrolled finger	Correct ID/name and timestamp logged
Unknown finger	Finger not enrolled	Rejected; no attendance row
Duplicate scan	Same enrolled ID again that day	Duplicate warning; no new row
RTC retention	Power cycle with RTC backup cell	Time continues
SD logging	Remove card after safe shutdown	`ATTEND.CSV` contains records
Important limitations and safety
·	Confirm the exact fingerprint module supports the Adafruit-compatible UART protocol and baud rate. The sketch defaults to 57600 baud; change `FINGER\_BAUD` if required by the module manual.
·	Some fingerprint modules require 3.3V supply; others accept 5V. Follow the exact module datasheet and ensure the supply can provide the required current.
·	Use logic-level conversion between a 5V Arduino TX and a 3.3V-only sensor RX.
·	Use a 5V-compatible microSD module or external level shifting/regulation.
·	The sketch provides local SD-card logging, not cloud database synchronization or network access control.
·	Use consent and appropriate access controls when collecting biometric data. Do not use real people's biometric data in a public demonstration or repository.
Biometric Attendance System (Simulation)
A beginner-friendly Arduino Uno attendance project built for Wokwi when no physical hardware is available.
Important simulation note
This project does not perform real fingerprint recognition. Wokwi's Serial Monitor is used as a mock fingerprint reader: entering a registered ID represents the ID returned by a fingerprint sensor after a successful match. This lets you demonstrate the attendance logic, input handling, LCD feedback, duplicate prevention, and real-time event logging without collecting biometric data.
The timestamp is elapsed simulation time (`HH:MM:SS`) from when the program starts. It is not a real date/time clock. The log is printed as CSV in the Serial Monitor; copy those rows into a file named `attendance.csv` to save a sample attendance record.
Features
·	Three demo users: `101` (Aarav), `102` (Diya), and `103` (Kabir).
·	Serial input simulates a fingerprint reader returning a registered template ID.
·	LCD shows accepted, duplicate, or rejected status.
·	Each student can be marked present only once per simulation run.
·	Unknown IDs are rejected.
·	Attendance events are printed as CSV rows.
·	`STATUS` displays the attendance state; `HELP` displays commands.
Components
Component	Purpose
Arduino Uno (Wokwi)	Microcontroller and program execution
16x2 LCD (Wokwi)	Displays scan and attendance status
Wokwi Serial Monitor	Simulates the fingerprint reader input and displays logs

Circuit connections
The LCD is wired in 4-bit parallel mode. The `diagram.json` file already contains these connections.
Arduino Uno	LCD 16x2
GND	VSS
5V	VDD
GND	RW
D12	RS
D11	E
D5	D4
D4	D5
D3	D6
D2	D7
5V	A (backlight)
GND	K (backlight)
—	V0 not used in this simulation
Run it in Wokwi
·	Open Wokwi and create a new Arduino Uno project.
·	Replace the contents of `sketch.ino` with this repository's `sketch.ino`.
·	Open `diagram.json` in the project and replace its contents with this repository's `diagram.json`.
·	Start the simulation. The LCD should show `Scan fingerprint`.
·	Open the Serial Monitor. Set the line ending to Newline if needed and the baud rate to 115200.
·	Enter `101`, `102`, or `103`, then send the line.
Test plan
Test	Input	Expected result
Registered user	`101`	Aarav is marked present; CSV status `ACCEPTED`
Second registered user	`102`	Diya is marked present; CSV status `ACCEPTED`
Duplicate scan	`101` again	No second attendance mark; CSV status `DUPLICATE`
Unknown ID	`999`	LCD shows access denied; CSV status `REJECTED`
Attendance summary	`STATUS`	Lists all three users and their current attendance state
Example CSV output
```csv
student\_id,student\_name,elapsed\_time,status
101,Aarav,00:00:08,ACCEPTED
101,Aarav,00:00:13,DUPLICATE
999,UNKNOWN,00:00:18,REJECTED
102,Diya,00:00:24,ACCEPTED
```
The elapsed times above are examples; your simulation will produce different values.
How the system works
Limitations and possible hardware upgrade
10.	The simulated input is not biometric proof; it is an ID-entry substitute for demonstrating the software flow.
11.	Attendance is held in RAM and resets when the simulation restarts.
12.	The Serial Monitor CSV output must be copied into a file to preserve it.
13.	The elapsed-time clock resets with the simulation and does not provide a calendar date.
For a physical version, a compatible UART fingerprint module can return a stored template ID to the microcontroller. A real deployment should use an RTC or a trusted time source, persistent storage, access controls, and a clear consent/retention policy. Store template identifiers where possible; do not store raw fingerprint images for this classroom demo.
Skills demonstrated
·	C/C++ programming for Arduino
·	Serial communication (UART)
·	LCD interfacing
·	Input validation and lookup tables
·	Timed event logging using `millis()`
·	Basic attendance state management

