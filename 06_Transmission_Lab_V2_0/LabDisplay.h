#pragma once
#include <Arduino.h>
#include <cstdio>
#include <cstring>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include "LabConfig.h"
namespace Lab {
struct Display {
 hd44780_I2Cexp lcd;
 bool ok=false; char last[4][21]={};
 bool begin(){
  Wire.begin(SDA_PIN,SCL_PIN);
  Wire.setClock(100000);
  int rc=lcd.begin(LCD_COLS,LCD_ROWS);
  ok=rc==0;
  if(ok)lcd.backlight();
  else Serial.printf("LCD init error: %d (check I2C, level shifter and contrast)\n",rc);
  return ok;
 }
 void line(uint8_t row,const char*s){
  if(!ok||row>=4)return;
  char padded[21];snprintf(padded,sizeof(padded),"%-20.20s",s);
  if(strcmp(last[row],padded)==0)return;
  lcd.setCursor(0,row);lcd.print(padded);memcpy(last[row],padded,21);
 }
};
}
