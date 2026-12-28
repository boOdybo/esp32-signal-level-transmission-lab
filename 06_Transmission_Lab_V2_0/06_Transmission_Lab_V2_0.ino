/*
 * TronicsHub Transmission Lab V2.0
 * ESP32-WROOM-32 | Low voltage resistive short-circuit demonstrator
 * No transformer, no current sensor, no external source on line network.
 */
#include "LabHardware.h"
#include "LabDisplay.h"
#include "Dashboard.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ctype.h>
using namespace Lab;

Display display;
WebServer server(80);
Scanner scanner;
Confirmation confirmation;
Matrix measured={},baseline={},calSum={},calFirst={};
bool apOK=false,calibrated=false,calActive=false,showMatrix=true;
uint8_t calCount=0;
uint32_t scanCount=0, lastStart=0, lastLCD=0, lastSerial=0;
const char* message="Remove all jumpers, then calibrate.";
char calIssue[128]={};
bool calRejected=false;
Result latest;
struct StoredCal { uint32_t version; Matrix data; };
struct Event { uint32_t seconds; uint8_t mask,tower; float iMA,error; };
constexpr uint8_t LOG_LEN=20;
Event events[LOG_LEN]={};
uint8_t eventHead=0,eventCount=0;

bool loadCal(){
 Preferences p;
 if(!p.begin("gridlab",true))return false;
 StoredCal s={};
 bool ok=p.getBytesLength("base")==sizeof(s)&&p.getBytes("base",&s,sizeof(s))==sizeof(s);
 p.end();
 if(!ok||s.version!=CAL_VERSION||!validBaseline(s.data))return false;
 memcpy(baseline,s.data,sizeof(baseline));return true;
}
bool saveCal(){
 StoredCal s={};s.version=CAL_VERSION;memcpy(s.data,baseline,sizeof(baseline));
 Preferences p;if(!p.begin("gridlab",false))return false;
 bool ok=p.putBytes("base",&s,sizeof(s))==sizeof(s);p.end();return ok;
}
State currentState(){
 if(calActive)return CALIBRATING;
 if(!calibrated)return WAIT_CAL;
 if(!confirmation.ready())return VERIFYING;
 return confirmation.confirmed.state;
}
void resetConfirm(){
 confirmation.reset();latest=Result();setLEDs(false);
}
void startCalibration(){
 if(calActive)return;
 scanner.stop();calActive=true;calRejected=false;calIssue[0]=0;calCount=0;memset(calSum,0,sizeof(calSum));
 resetConfirm();
 message="Calibrating: keep all fault jumpers removed.";
 Serial.println(message);
}
void finishCalibration(bool good){
 calActive=false;
 if(good && validBaseline(calSum)){
   memcpy(baseline,calSum,sizeof(baseline));calibrated=true;
   bool saved=saveCal();
   message=saved?"Calibration saved.":"Calibration accepted; NVS save failed.";
 }else{
   calRejected=true;
   if(!calIssue[0])snprintf(calIssue,sizeof(calIssue),"Calibration rejected: invalid average.");
   message=calIssue;
   if(calibrated)Serial.println("Previous calibration retained.");
 }
 resetConfirm();Serial.println(message);
}
void logFault(const Result &r){
 events[eventHead]={millis()/1000,r.mask,r.tower,r.sourceMA,r.error};
 eventHead=(eventHead+1)%LOG_LEN;if(eventCount<LOG_LEN)eventCount++;
}
void processScan(){
 scanCount++;
 if(calActive){
   // Reject each scan rather than average away a temporary fault.
   for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++){
     const float v=measured[i][j];
     if(!baselineValueOK(v,i==j)){
       snprintf(calIssue,sizeof(calIssue),"Calibration rejected: %c->%c %.3f V (%s).",
          LINE[i],LINE[j],v,i==j?"HIGH must be 2.10-3.60 V":"LOW must be below 0.200 V");
       finishCalibration(false);return;
     }
     if(calCount&&fabsf(v-calFirst[i][j])>CAL_STABILITY_V){
       snprintf(calIssue,sizeof(calIssue),"Calibration rejected: unstable %c->%c %.3f V (first %.3f V).",
          LINE[i],LINE[j],v,calFirst[i][j]);
       finishCalibration(false);return;
     }
   }
   if(!calCount)memcpy(calFirst,measured,sizeof(calFirst));
   for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)calSum[i][j]+=measured[i][j]/CAL_SCANS;
   ++calCount;
   Serial.printf("Calibration scan %u/%u OK\n",(unsigned)calCount,(unsigned)CAL_SCANS);
   if(calCount>=CAL_SCANS)finishCalibration(true);
   return;
 }
 if(!calibrated)return;
 latest=classify(measured,baseline);
 bool changed=confirmation.push(latest);
 if(changed && confirmation.confirmed.state==FAULT)logFault(confirmation.confirmed);
}

void updateLEDs(){
 State s=currentState();
 for(uint8_t i=0;i<N;i++){
  bool on=s==NORMAL||(s==FAULT&&!has(confirmation.confirmed.mask,i))
    ||(s==UNKNOWN&&((millis()/350)%2==0));
  digitalWrite(LED[i],on?HIGH:LOW);
 }
}
void updateLCD(){
 if(millis()-lastLCD<200)return;lastLCD=millis();
 State s=currentState();char b[48],name[8];
 const Result &r=confirmation.confirmed;
 display.line(0,"TronicsHub Grid Lab");
 switch(s){
 case WAIT_CAL:
  display.line(1,calRejected?"CALIBRATION REJECTED":"CALIBRATION NEEDED");
  display.line(2,calRejected?"See Serial / Web":"Remove fault links");display.line(3,"C / Web: Calibrate");break;
 case CALIBRATING:
  display.line(1,"CALIBRATING...");snprintf(b,sizeof(b),"Scans: %u/%u",(unsigned)calCount,(unsigned)CAL_SCANS);
  display.line(2,b);display.line(3,"Keep lines separate");break;
 case VERIFYING:
  display.line(1,"VERIFYING NETWORK");snprintf(b,sizeof(b),"Stable scans: %u/%u",(unsigned)confirmation.streak,(unsigned)CONFIRM_SCANS);
  display.line(2,b);display.line(3,"Please wait");break;
 case NORMAL:
  display.line(1,"NO SHORT DETECTED");display.line(2,"R:OK Y:OK B:OK N:OK");
  display.line(3,apOK?WiFi.softAPIP().toString().c_str():"WiFi unavailable");break;
 case FAULT:
  faultName(r.mask,name);snprintf(b,sizeof(b),"FAULT: %s",name);display.line(1,b);
  snprintf(b,sizeof(b),"T%u  DIST: %.0f km",(unsigned)r.tower,r.tower*KM_PER_TOWER);display.line(2,b);
  snprintf(b,sizeof(b),"I test: %.3f mA",r.sourceMA);display.line(3,b);break;
 case UNKNOWN:
  display.line(1,"UNKNOWN / CHECK");display.line(2,"Not a trusted match");
  if(isfinite(r.error))snprintf(b,sizeof(b),"Error: %.0f mV",r.error*1000);else snprintf(b,sizeof(b),"Check ADC / wiring");
  display.line(3,b);break;
 }
}
void report(){
 if(millis()-lastSerial<1000)return;lastSerial=millis();
 State s=currentState();const Result &r=confirmation.confirmed;
 Serial.printf("\n[%lu] %s | LCD=%s | AP=%s\n",(unsigned long)scanCount,stateName(s),display.ok?"OK":"FAIL",apOK?"OK":"FAIL");
 if(showMatrix)printMatrix(measured);
 if(s==WAIT_CAL||s==CALIBRATING||calRejected)Serial.println(message);
 if(s==FAULT){char name[8];faultName(r.mask,name);
  Serial.printf("Fault %s (%s) | T%u @ %.0f km | estimate %.3f km\n",name,category(r.mask),(unsigned)r.tower,r.tower*KM_PER_TOWER,r.estimatedKM);
  Serial.printf("Sense %.3f V | return %.3f mA | source %.3f mA | error %.1f | margin %.1f mV\n",
      r.sense,r.returnMA,r.sourceMA,r.error*1000,r.margin*1000);
 }else if(s==UNKNOWN)Serial.printf("Error: %.1f mV | Margin: %.1f mV\n",r.error*1000,r.margin*1000);
 Serial.print("LED: ");for(uint8_t i=0;i<N;i++)Serial.printf("%c=%s ",LINE[i],digitalRead(LED[i])?"ON":"OFF");Serial.println();
}
void appendNum(String&s,float x,unsigned int digits=4){if(isfinite(x))s+=String(x,digits);else s+="null";}
void appendMatrix(String&s,const Matrix&m){
 s+="[";for(uint8_t i=0;i<N;i++){if(i)s+=",";s+="[";for(uint8_t j=0;j<N;j++){if(j)s+=",";appendNum(s,m[i][j]);}s+="]";}s+="]";
}
void httpJSON(int status,const String &s){
 server.sendHeader("Cache-Control","no-store");
 server.send(status,"application/json",s);
}
void sendStatus(){
 State st=currentState();Result r=confirmation.confirmed;
 bool fault=st==FAULT, metrics=fault||st==UNKNOWN;char name[8];faultName(fault?r.mask:0,name);
 String s;s.reserve(4600);
 s+="{\"state\":\"";s+=stateName(st);s+="\",\"message\":\"";s+=message;
 s+="\",\"calibrated\":";s+=calibrated?"true":"false";
 s+=",\"calProgress\":";s+=String(calCount);
 s+=",\"calTotal\":";s+=String(CAL_SCANS);
 s+=",\"streak\":";s+=String(confirmation.streak);s+=",\"confirmTotal\":";s+=String(CONFIRM_SCANS);
 s+=",\"lcd\":";s+=display.ok?"true":"false";
 s+=",\"scan\":";s+=String(scanCount);
 s+=",\"uptime\":";s+=String(millis()/1000);
 s+=",\"clients\":";s+=String(WiFi.softAPgetStationNum());
 s+=",\"mask\":";s+=String(fault?r.mask:0);
 s+=",\"tower\":";s+=String(fault?r.tower:0);
 s+=",\"fault\":\"";s+=name;s+="\",\"category\":\"";s+=fault?category(r.mask):"-";s+="\"";
 s+=",\"km\":";appendNum(s,fault?r.tower*KM_PER_TOWER:NAN);
 s+=",\"estimatedKM\":";appendNum(s,fault?r.estimatedKM:NAN,3);
 s+=",\"senseV\":";appendNum(s,fault?r.sense:NAN);
 s+=",\"returnMA\":";appendNum(s,fault?r.returnMA:NAN);
 s+=",\"sourceMA\":";appendNum(s,fault?r.sourceMA:NAN);
 s+=",\"errorMV\":";appendNum(s,metrics?r.error*1000:NAN,1);
 s+=",\"marginMV\":";appendNum(s,metrics?r.margin*1000:NAN,1);
 s+=",\"leds\":[";for(uint8_t i=0;i<N;i++){if(i)s+=",";s+=digitalRead(LED[i])?"true":"false";}s+="]";
 s+=",\"matrix\":";appendMatrix(s,measured);
 s+=",\"baseline\":";appendMatrix(s,baseline);
 s+=",\"history\":[";
 for(uint8_t i=0;i<eventCount;i++){
  if(i)s+=",";const Event&e=events[(eventHead+LOG_LEN-1-i)%LOG_LEN];faultName(e.mask,name);
  s+="{\"seconds\":";s+=String(e.seconds);s+=",\"fault\":\"";s+=name;s+="\",\"tower\":";s+=String(e.tower);
  s+=",\"km\":";appendNum(s,e.tower*KM_PER_TOWER,0);
  s+=",\"sourceMA\":";appendNum(s,e.iMA,3);s+=",\"errorMV\":";appendNum(s,e.error*1000,1);s+="}";
 }
 s+="]}";httpJSON(200,s);
}
void startWeb(){
 WiFi.mode(WIFI_AP);
 apOK=WiFi.softAP(AP_NAME,AP_PASS);
 if(!apOK){Serial.println("AP failed; serial and LCD still work.");return;}
 server.on("/",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",DASHBOARD);});
 server.on("/api/status",HTTP_GET,sendStatus);
 server.on("/api/calibrate",HTTP_POST,[]{
  if(calActive){httpJSON(409,"{\"ok\":false,\"message\":\"Calibration already running\"}");return;}
  if(server.arg("confirm")!="1"){httpJSON(400,"{\"ok\":false,\"message\":\"Confirmation required\"}");return;}
  startCalibration();httpJSON(202,"{\"ok\":true,\"message\":\"Calibration started\"}");
 });
 server.on("/api/reset",HTTP_POST,[]{
  if(calActive){httpJSON(409,"{\"ok\":false,\"message\":\"Calibration in progress\"}");return;}
  resetConfirm();message="Rechecking network.";httpJSON(202,"{\"ok\":true}");
 });
 server.onNotFound([]{httpJSON(404,"{\"error\":\"Not found\"}");});
 server.begin();Serial.print("AP: ");Serial.println(AP_NAME);Serial.print("http://");Serial.println(WiFi.softAPIP());
}
void commands(){
 while(Serial.available()){
  char c=toupper(Serial.read());
  if(c=='C'){if(!calActive)startCalibration();}
  else if(c=='R'){if(!calActive){resetConfirm();message="Rechecking network.";}}
  else if(c=='M')showMatrix=!showMatrix;
  else if(c=='H')Serial.println("C calibrate (remove jumpers first) | R recheck | M toggle matrix | H help");
 }
}
void setup(){
 Serial.begin(115200);setupIO();display.begin();
 calibrated=loadCal();
 message=calibrated?"Stored calibration loaded.":"Remove all jumpers, then calibrate.";
 Serial.println("Transmission Lab V2.0.1 (ADC floor fix)");
 Serial.println(message);Serial.println("C calibrate | R recheck | M matrix | H help");
 startWeb();updateLEDs();updateLCD();
}
void loop(){
 if(apOK)server.handleClient();
 commands();
 if(!scanner.active&&millis()-lastStart>=200){lastStart=millis();scanner.begin();}
 if(scanner.tick(measured))processScan();
 updateLEDs();updateLCD();report();
 delay(1);
}
