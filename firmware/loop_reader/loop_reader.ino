// Solar 4-20 mA loop reader: Seeed XIAO nRF52840 + Wio-SX1262 + 100 ohm in the loop.
// It reads any sender with a 4-20 mA output, and turns the current into the sender's own value. The
// loop either gets its 15 V from here, for a moment at a time, or has a supply of its own. The
// program finds out which by itself. Sleeping, radio, LoRaWAN and settings are in sensor_node.h,
// which every sensor product shares.
#include "sensor_node.h"
#include "loop_math.h"

constexpr uint8_t PIN_SIGNAL = D0;      // the loop's current through 100 ohm
                                        // Cut the XIAO's D0 pin: the radio board pulls it to 3V3
constexpr uint8_t PIN_LOOP_POWER = D6;  // HIGH switches the 15 V step-up board on

loop420::LimitWatch limitWatch;
loop420::FaultWatch faultWatch;

int32_t loopUa = 0;    // as last measured
bool good = false;     // and whether it can be a reading
bool haveLook = false;
uint32_t lookedAt = 0, lookAgainMs = 0;

bool alarmTold = false, faultTold = false;  // as the receiver knows them
bool alarmSent = false, faultSent = false;  // as in the report on its way

int32_t meanUa() {
  uint16_t readings[20];
  for (uint16_t& r : readings) {
    r = analogRead(PIN_SIGNAL);  // sensor_node.h has set 12 bits over 3.0 V
    delay(4);
  }
  return loop420::microamps(loop420::middleMean(readings, sizeof(readings) / sizeof(readings[0])), setting(sensorlink::kScale));
}

int32_t settledUa(uint32_t warmUpMs) {
  loop420::Settling settling;
  const uint32_t start = millis();
  while (!settling.add(meanUa(), millis() - start, warmUpMs, warmUpMs + SETTLE_MS)) {}
  return settling.microamps();
}

// Returns how long our 15 V were on: 0 if the loop has its own supply.
uint32_t measureLoop() {
  pinMode(PIN_SIGNAL, INPUT);
  delay(30);  // the capacitor on the signal needs about 25 ms
  uint32_t onMs = 0;
  if (meanUa() >= loop420::kOutsideUa) {
    loopUa = settledUa(0);
  } else {
    const uint32_t start = millis();
    digitalWrite(PIN_LOOP_POWER, HIGH);
    delay(30);
    loopUa = settledUa(setting(sensorlink::kWarmUpS) * 1000UL);
    digitalWrite(PIN_LOOP_POWER, LOW);
    onMs = millis() - start;
  }
  pinMode(PIN_SIGNAL, INPUT_PULLDOWN);
  return onMs;
}

int32_t value() { return loop420::valueOf(loopUa, setting(sensorlink::kValueAt4), setting(sensorlink::kValueAt20)); }

void look() {
  lookAgainMs = loop420::lookAgainMs(measureLoop(), LOOK_OUTSIDE_MS, LOOK_POWERED_MS, REST_PER_ON_TIME);
  lookedAt = millis();
  haveLook = true;
  good = loop420::plausible(loopUa);
  faultWatch.update(good);
  if (good) {
    limitWatch.update(value(), setting(sensorlink::kLowValue), setting(sensorlink::kHighValue),
                      setting(sensorlink::kValueAt20) - setting(sensorlink::kValueAt4),
                      setting(sensorlink::kAlarmDelayMin) * 60000UL, lookedAt);
  } else if (faultWatch.fault()) {
    limitWatch.unknown();
  }
}

// ---------- What every sensor product has to give ----------

void prepareSensor() {
  digitalWrite(PIN_LOOP_POWER, LOW);
  pinMode(PIN_LOOP_POWER, OUTPUT);
  digitalWrite(PIN_LOOP_POWER, LOW);
  pinMode(PIN_SIGNAL, INPUT_PULLDOWN);
}

void measure(sensorlink::Report& report, float chipC) {
  // A slow sender is not switched on again for every report: the last look is sent instead.
  if (!haveLook || lookAgainMs <= LOOK_POWERED_MS || millis() - lookedAt >= lookAgainMs) look();
  alarmSent = limitWatch.alarm();
  faultSent = faultWatch.fault();
  if (good) report.values.add(sensorlink::kScaledValue, value());
  report.values.add(sensorlink::kLoopCurrent, loop420::centiMilliamps(loopUa));
  // Also after a single bad look, so that a warning is never taken as told without being sent
  if (!faultSent) report.values.add(sensorlink::kAlarm, alarmSent);
  report.values.add(sensorlink::kSensorFault, faultSent);
  report.values.add(sensorlink::kTemperature, lroundf(chipC * 10));
}

// Asked every two seconds during sleep.
bool reportNow() {
  static bool tooEmpty = false;
  if (millis() - lookedAt >= lookAgainMs) {
    // Leave the loop alone when the battery is nearly empty.
    tooEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (tooEmpty) lookedAt = millis();
    else look();
  }
  if (tooEmpty) return false;
  return limitWatch.alarm() != alarmTold || faultWatch.fault() != faultTold;
}

void reported(bool delivered) {
  if (!delivered) return;
  alarmTold = alarmSent;
  faultTold = faultSent;
}

void setup() { beginNode(); }
void loop() { runNode(); }
