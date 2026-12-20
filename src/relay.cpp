#include "relay.h"
#include "config.h"
#include "storage.h"
Relay relay;
void Relay::begin(){ for(uint8_t i=0;i<RELAY_COUNT;i++){ states[i]=false; digitalWrite(RELAY_PINS[i],HIGH); pinMode(RELAY_PINS[i],OUTPUT); digitalWrite(RELAY_PINS[i],HIGH); storage.setRelay(i,false); } }
void Relay::setRelay(uint8_t ch,bool state,RelaySource source){ (void)source; if(ch>=RELAY_COUNT)return; states[ch]=state; digitalWrite(RELAY_PINS[ch],state?LOW:HIGH); storage.setRelay(ch,state); }
bool Relay::getRelay(uint8_t ch) const { return ch<RELAY_COUNT ? states[ch] : false; }
