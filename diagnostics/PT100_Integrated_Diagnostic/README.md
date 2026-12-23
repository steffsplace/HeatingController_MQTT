# V3.3 hardware gate: integrated PT100 diagnostic

Status: diagnostic prepared; NOT hardware validated. Main remains V3.2.
Base: main at b00ef2074228ef5d1d4c2a46434370a2aaaf5803.

## Run the standalone sketch

1. Isolate power to pumps, valve actuators and heat sources before flashing.
   This sketch replaces the running controller and does not initialize or guarantee output states.
2. Install Arduino_PortentaMachineControl (API checked against upstream 1.0.5)
   and its ArduinoRS485 dependency, plus the Arduino Mbed OS Portenta Boards core.
3. Open diagnostics/PT100_Integrated_Diagnostic/PT100_Integrated_Diagnostic.ino
   as a separate sketch, not as a tab in HeatingController_MQTT.ino.
4. Select Portenta H7, M7 core and the correct USB port. Verify, then upload.
5. Open Serial Monitor at 115200 baud. Reset if the startup banner was missed.
6. Record the board/carrier revision, core/library versions and at least ten
   complete 0/1/2 cycles. Each channel is measured about every three seconds.

Use the three temperature-probe connector groups TPx/TNx/RTDx (x=0,1,2).
For a three-wire PT100, its two leads on the same end of the element go to
TPx and RTDx; the other lead goes to TNx. Confirm the same-end pair with
an ohmmeter on the disconnected probe rather than relying only on colour.
Do not add a TP-to-RTD jumper for three-wire operation.
Never connect 24 V or GND to temperature probe terminals.
Check the official pinout for your carrier revision before connecting.

The integrated reference is 400 ohms (Arduino example), nominal PT100 is
100 ohms at 0 C. Do not substitute the common external-board 430 ohm value.
Near ordinary room temperature, roughly 108-112 ohms is plausible.
Compare against an independent thermometer; this is not a calibration.

## Test and return results

- Keep all three probes together at a steady temperature. Confirm plausible
  values and zero fault bytes on every channel.
- Warm only one probe at a time. Confirm physical connector/channel identity;
  this also detects reversed channel ordering on different carrier revisions.
- With actuator power still isolated, power down, disconnect one probe, restart
  and record the affected channel's INVALID/fault output. The other channels
  should continue updating. Power down before reconnecting, restart and check
  recovery. Repeat for each channel.
- Report any nonzero faults, INVALID readings, unchanged/extreme values or
  wrong-channel response, with the complete serial lines.
- Return transmitter model and configured temperature range for each future
  4-20 mA input, plus the actual valve/pump terminal wiring before integration.

A zero fault byte alone does not prove correct wiring. The sketch also checks
raw endpoints, finite temperature and the PT100 physical range (-200..850 C).
These are diagnostic limits, not safe operating limits for the heating plant.
Raw resistance and temperature are separate conversions; both fault bytes
are captured because the next read clears the converter fault latch.

## Timing limitation

No delay() is added to the sketch loop. Upstream 1.0.5 selectChannel() waits
150 ms; each conversion waits 10 + 65 ms. Two conversions therefore take
about 300 ms per channel, plus overhead, shown as read_ms. This diagnostic
is not a fully asynchronous driver. Do not copy its calls into a timing
critical valve-control loop without isolating acquisition from output service.

## V3.3 implementation after hardware testing

- TemperatureSensor.h/.cpp: replace three Adafruit CS-pin objects (10/11/12)
  with one integrated RTD service and channels 0..2. Cache samples with validity,
  fault flags and timestamps. Keep faulted values out of regulation.
- Add three analog current inputs using Arduino_PortentaMachineControl.
  Confirm input mode, transmitter supply/wiring, scaling and fault behaviour
  from hardware documentation and configured transmitter ranges first.
- Config.h: distinguish NUM_CIRCUITS=3 from NUM_TEMPERATURES=6; configure
  per-input scaling and per-circuit operating limits/stale deadlines.
  Existing pin numbers are MCU pins, not a verified PMC terminal assignment.
  Six valve directions plus three pumps require nine independent signals;
  validate available output hardware and any expansion before regulation.
- HeatingController_MQTT.ino: remove delay(500), duplicate publishing block
  and repeated sensor reads. Service output deadlines continuously and use
  cached samples. Resolve RTD blocking via isolated acquisition/appropriate
  scheduling; account for Ethernet connection blocking as well.
- ValveController.h/.cpp: add explicit stop/fault handling, mutually exclusive
  directions and startup/off interlocks. Determine safe valve position and
  pump behaviour with the actual hydraulic system; do not assume pump-off
  is safe for every heating system. Verify maximum pulse length during
  sensor faults, network failure and millis rollover.
- MQTTClient.h/.cpp: preserve heating/target/1..3 and heating/pump/1..3,
  heating/status/1..3 and heating/temperature/1..3.
  Preserve actual status payload keys temp and error (README currently differs).
  Extend heating/temperature/4..6 only as measurement channels.
  Define fault/availability reporting without publishing invalid numeric
  temperatures as healthy data. Validate complete command payloads and limits.
  Add 115200-baud connection/subscription/publication diagnostics, bounded
  reconnect attempts and tests with broker absent while local control runs.
- README.md: correct hardware/API, payload examples and timing claims; the
  referenced node_red_heating_flow.json is absent from main.
  Rename gitignore to .gitignore on the development branch at integration.
- Validate sensor failure/recovery, stale samples, invalid MQTT commands,
  broker disconnect/reconnect, output interlocks and power-cycle behaviour
  before a controlled commissioning test.

Ebyte Modbus TCP remains outside this branch's development stage. Its later
Node-RED/Mosquitto integration on Raspberry Pi is independent.

## Upstream references

- https://github.com/arduino-libraries/Arduino_PortentaMachineControl/blob/main/examples/Temp_probes_RTD/Temp_probes_RTD.ino
- https://github.com/arduino-libraries/Arduino_PortentaMachineControl/blob/main/src/RTDTempProbeClass.cpp
- https://github.com/arduino-libraries/Arduino_PortentaMachineControl/blob/main/src/utility/MAX31865/MAX31865.cpp
- https://content.arduino.cc/assets/Pinout_MachineControl_latest.pdf

## Validation so far

Reviewed the sketch against upstream public method signatures and conversion/
fault handling. Arduino CLI is not installed in this workspace, so no target
compile or hardware test has been performed. Compile in Arduino IDE before
uploading and retain the output if verification fails.
