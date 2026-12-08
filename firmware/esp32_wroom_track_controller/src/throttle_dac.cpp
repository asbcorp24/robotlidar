#include <Arduino.h>
#include <Wire.h>
#include "throttle_dac.h"

extern TwoWire OledWire;
namespace {
constexpr uint8_t ADDRESS=0x60;
constexpr uint16_t FULL_SCALE_MV=5000;
bool ready=false;

// Multi-write: VREF=VDD, normal output, gain=1, UDAC=0.
// These commands only update volatile registers; EEPROM is never written.
void appendChannel(uint8_t channel, uint16_t code) {
  OledWire.write(0x40 | (channel << 1));
  OledWire.write((code >> 8) & 0x0F);
  OledWire.write(code & 0xFF);
}
bool zeroAll() {
  OledWire.beginTransmission(ADDRESS);
  for(uint8_t channel=0; channel<4; ++channel) appendChannel(channel,0);
  return OledWire.endTransmission()==0;
}
}

bool initializeThrottleDac() {
  ready=zeroAll();
  if(ready) Serial.println("EVT,MCP4728,READY,0x60,A_LEFT_B_RIGHT_C_BRUSH_D_ZERO");
  else Serial.println("ERR,MCP4728_INIT_FAILED,0x60");
  return ready;
}

bool throttleDacReady() { return ready; }

bool writeThrottleDac(ThrottleChannel channel, uint16_t mv) {
  if(static_cast<uint8_t>(channel)>2) return false;
  if(!ready) {
    // Best effort only: an ACK here must never clear the latched fault.
    if(mv==0) zeroAll();
    return false;
  }
  const uint16_t code=uint32_t(min<uint16_t>(mv,FULL_SCALE_MV))*4095/FULL_SCALE_MV;
  OledWire.beginTransmission(ADDRESS);
  appendChannel(static_cast<uint8_t>(channel),code);
  if(OledWire.endTransmission()==0) return true;
  ready=false;
  Serial.println("ERR,MCP4728_WRITE_FAILED,0x60");
  zeroAll();
  return false;
}
