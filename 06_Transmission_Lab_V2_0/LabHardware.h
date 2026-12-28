#pragma once
#include <Arduino.h>
#include <cstring>
#include "FaultModel.h"
namespace Lab {
inline void allLow(){for(uint8_t pin:SOURCE)digitalWrite(pin,LOW);}
inline void setLEDs(bool on){for(uint8_t pin:LED)digitalWrite(pin,on?HIGH:LOW);}
inline void setupIO(){
 analogReadResolution(12);
 for(uint8_t i=0;i<N;i++){
   pinMode(SOURCE[i],OUTPUT);digitalWrite(SOURCE[i],LOW);
   pinMode(SENSE[i],INPUT);analogSetPinAttenuation(SENSE[i],ADC_11db);
   pinMode(LED[i],OUTPUT);digitalWrite(LED[i],LOW);
 }
}
inline float readV(uint8_t ch){
 analogReadMilliVolts(SENSE[ch]);uint32_t s=0;
 for(uint16_t n=0;n<ADC_SAMPLES;n++){
   s+=analogReadMilliVolts(SENSE[ch]);delayMicroseconds(80);
 }
 return fmaxf(0, float(s)/(ADC_SAMPLES*1000.0f)*ADC_GAIN[ch]+ADC_OFFSET[ch]);
}
inline void excite(uint8_t i){allLow();delay(2);digitalWrite(SOURCE[i],HIGH);delay(SETTLE_MS);}
inline void scanBlocking(Matrix&m){
 for(uint8_t i=0;i<N;i++){excite(i);for(uint8_t j=0;j<N;j++)m[i][j]=readV(j);}
 allLow();
}
inline void printMatrix(const Matrix&m){
 Serial.println("Test       R       Y       B       N (V)");
 for(uint8_t i=0;i<N;i++){Serial.printf("%c     ",LINE[i]);for(float v:m[i])Serial.printf("%7.3f ",v);Serial.println();}
}
// Non-blocking between rows; only ADC burst for one row is synchronous.
struct Scanner {
 Matrix work={}; uint8_t row=0; bool active=false; uint32_t due=0;
 void begin(){allLow();delay(2);row=0;active=true;digitalWrite(SOURCE[0],HIGH);due=millis()+SETTLE_MS;}
 bool tick(Matrix&out){
  if(!active||(int32_t)(millis()-due)<0)return false;
  for(uint8_t j=0;j<N;j++)work[row][j]=readV(j);
  allLow();
  if(++row==N){memcpy(out,work,sizeof(work));active=false;return true;}
  delay(2);digitalWrite(SOURCE[row],HIGH);due=millis()+SETTLE_MS;return false;
 }
 void stop(){allLow();active=false;}
};
}
