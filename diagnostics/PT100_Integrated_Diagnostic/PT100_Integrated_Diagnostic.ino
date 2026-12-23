/*
 * HeatingController V3.3 - standalone integrated PT100 diagnostic.
 * Open this folder as its own Arduino sketch. Portenta H7 M7 only.
 * Bench test with actuator power isolated: this sketch does not manage outputs.
 */
#include <Arduino_PortentaMachineControl.h>
#include <math.h>

constexpr float kNominalOhms = 100.0f;
constexpr float kReferenceOhms = 400.0f; // Integrated PMC reference, not 430 ohms.
constexpr uint32_t kChannelIntervalMs = 1000;
uint32_t lastReadMs = 0;
uint8_t channel = 0;
bool ready = false;

void printFault(uint8_t fault) {
  if (fault & 0x80) Serial.print(" HIGH_THRESHOLD");
  if (fault & 0x40) Serial.print(" LOW_THRESHOLD");
  if (fault & 0x20) Serial.print(" REFIN_LOW");
  if (fault & 0x10) Serial.print(" REFIN_HIGH_OR_FORCE_OPEN");
  if (fault & 0x08) Serial.print(" RTDIN_LOW_OR_FORCE_OPEN");
  if (fault & 0x04) Serial.print(" OVER_UNDERVOLTAGE");
}

void setup() {
  Serial.begin(115200);
  // Bounded wait: operation must not depend on an attached Serial Monitor.
  const uint32_t start = millis();
  while (!Serial && (uint32_t)(millis() - start) < 3000) {}
  Serial.println("HeatingController V3.3 PT100 diagnostic; 3-wire; Rref=400; R0=100");
  Serial.println("PMC channel 0/1/2 maps to future temperature topic 1/2/3.");
  Serial.println("Actuator power must be isolated. No regulation or MQTT in this sketch.");
  ready = MachineControl_RTDTempProbe.begin(THREE_WIRE);
  Serial.println(ready ? "Library initialized; verify each channel physically." : "INIT_FAILED");
}

void loop() {
  const uint32_t now = millis();
  if (!ready || (uint32_t)(now - lastReadMs) < kChannelIntervalMs) return;
  lastReadMs = now;
  const uint32_t start = millis();
  MachineControl_RTDTempProbe.selectChannel(channel);
  // First conversion provides raw resistance; capture faults BEFORE another
  // conversion, because readRTD() internally clears the converter fault latch.
  const uint32_t raw = MachineControl_RTDTempProbe.readRTD();
  const uint8_t rawFault = MachineControl_RTDTempProbe.readFault();
  // Library temperature conversion performs a SECOND measurement.
  const float temperature = MachineControl_RTDTempProbe.readTemperature(kNominalOhms, kReferenceOhms);
  const uint8_t tempFault = MachineControl_RTDTempProbe.readFault();
  const uint8_t fault = rawFault | tempFault;
  const bool valid = fault == 0 && raw > 0 && raw < 32767 &&
                     isfinite(temperature) && temperature >= -200.0f && temperature <= 850.0f;

  Serial.print("ms="); Serial.print(millis());
  Serial.print(" channel="); Serial.print(channel);
  Serial.print(" raw="); Serial.print(raw);
  Serial.print(" resistance_ohm="); Serial.print(raw * kReferenceOhms / 32768.0f, 3);
  Serial.print(" temp_C=");
  if (valid) Serial.print(temperature, 2);
  else Serial.print("INVALID");
  Serial.print(" measured_C="); Serial.print(temperature, 2);
  Serial.print(" raw_fault=0x"); Serial.print(rawFault, HEX);
  Serial.print(" temp_fault=0x"); Serial.print(tempFault, HEX);
  printFault(fault);
  Serial.print(" read_ms="); Serial.println((uint32_t)(millis() - start));
  MachineControl_RTDTempProbe.clearFault();
  channel = (channel + 1) % 3;
}
