#include <Arduino.h>
#include <Wire.h>
#include <cassert>
#include <iostream>
#include "throttle_dac.h"

TestSerial Serial;
TwoWire OledWire;
uint32_t testNowMs=100;
uint8_t testPinModes[40]={},testPinLevels[40]={};
unsigned testPinWrites[40]={};

void expectZeroAll() {
  assert(OledWire.device==0x60);
  const auto& frame=OledWire.dacFrames.back();
  assert((frame==std::vector<uint8_t>{0x40,0,0,0x42,0,0,0x44,0,0,0x46,0,0}));
}
int main() {
  assert(!throttleDacReady());
  assert(!writeThrottleDac(ThrottleChannel::Left,1000));
  assert(OledWire.transactions==0);
  OledWire.failAt=1;
  assert(!initializeThrottleDac());
  assert(!throttleDacReady());
  assert(!writeThrottleDac(ThrottleChannel::Brush,1000));
  std::cout<<"PASS: missing DAC blocks all throttle channels\n";

  assert(initializeThrottleDac());
  expectZeroAll();
  std::cout<<"PASS: startup zeros A/B/C/D with VDD reference and no EEPROM writes\n";

  for(auto channel : {ThrottleChannel::Left,ThrottleChannel::Right,ThrottleChannel::Brush}) {
    assert(writeThrottleDac(channel,1000));
    assert(OledWire.device==0x60);
    assert((OledWire.dacFrames.back()==std::vector<uint8_t>{
      uint8_t(0x40|(uint8_t(channel)<<1)),0x03,0x33}));
  }
  assert(writeThrottleDac(ThrottleChannel::Right,6000));
  assert((OledWire.dacFrames.back()==std::vector<uint8_t>{0x42,0x0F,0xFF}));
  assert(!writeThrottleDac(static_cast<ThrottleChannel>(3),1000));
  std::cout<<"PASS: independent A/B/C addressing, 12-bit scaling, voltage clamp, D reserved\n";

  OledWire.failAt=OledWire.transactions+1;
  assert(!writeThrottleDac(ThrottleChannel::Brush,2500));
  assert(!throttleDacReady());
  expectZeroAll();
  const int transactions=OledWire.transactions;
  for(auto channel : {ThrottleChannel::Left,ThrottleChannel::Right,ThrottleChannel::Brush})
    assert(!writeThrottleDac(channel,1000));
  assert(OledWire.transactions==transactions);
  assert(!writeThrottleDac(ThrottleChannel::Left,0));
  expectZeroAll();
  assert(!throttleDacReady());
  std::cout<<"PASS: NACK zeros every channel and latches shared fault despite subsequent ACK\n";
}
