#pragma once
#include "LabConfig.h"
#include <math.h>
namespace Lab {
using Matrix=float[N][N];
enum State:uint8_t { WAIT_CAL, CALIBRATING, VERIFYING, NORMAL, FAULT, UNKNOWN };
struct Result { State state=UNKNOWN; uint8_t mask=0,tower=0;
  float error=NAN, margin=NAN, sense=NAN, returnMA=NAN, sourceMA=NAN, estimatedKM=NAN; };
inline bool has(uint8_t m,uint8_t i){return (m&(1u<<i))!=0;}
inline uint8_t count(uint8_t m){uint8_t k=0; for(uint8_t i=0;i<N;i++) k+=has(m,i); return k;}
inline const char* stateName(State s){
 switch(s){case WAIT_CAL:return "CAL_REQUIRED";case CALIBRATING:return "CALIBRATING";
 case VERIFYING:return "VERIFYING";case NORMAL:return "NORMAL";case FAULT:return "FAULT";default:return "UNKNOWN";}
}
inline const char* category(uint8_t m){
 const uint8_t k=count(m); const bool n=has(m,3);
 if(k==2) return n?"Line-to-Neutral":"Line-to-Line";
 if(k==3) return n?"Double-Line-to-Neutral":"Three-Line";
 if(k==4) return "Three-Line-to-Neutral";
 return "-";
}
inline void faultName(uint8_t m,char out[8]){
 uint8_t x=0; for(uint8_t i=0;i<N;i++) if(has(m,i)){if(x)out[x++]='-';out[x++]=LINE[i];}
 out[x]=0;
}
inline float pathR(uint8_t line,uint8_t tower){
 float r=RS[line]+ROUT[line]; for(uint8_t t=0;t<tower;t++)r+=RL[line][t];return r;
}
// Ideal low-resistance short of one conductor group at one tower.
// Source impedance and individually measured resistances may be configured.
inline float predict(uint8_t mask,uint8_t tower,uint8_t row,uint8_t col){
 float src=(col==row?HIGH_V[col]:LOW_V[col]);
 if(!has(mask,row)||!has(mask,col))return src;
 float sv=0,sg=0;
 for(uint8_t i=0;i<N;i++)if(has(mask,i)){
   float g=1.0f/pathR(i,tower);
   sv+=(i==row?HIGH_V[i]:LOW_V[i])*g;sg+=g;
 }
 float vf=sv/sg;
 return src+(vf-src)*(RS[col]+ROUT[col])/pathR(col,tower);
}
inline float corrected(const Matrix &m,const Matrix &base,uint8_t i,uint8_t j){
 return i==j?m[i][j]:fmaxf(0,m[i][j]-base[i][j]);
}
// A low-end ADC floor is clipping, not a constant offset on all voltages.
 // Compare each measured excess over baseline with the predicted excess.
inline float expectedCoupling(const Matrix &base,uint8_t mask,uint8_t tower,uint8_t i,uint8_t j){
 return fmaxf(0,predict(mask,tower,i,j)-base[i][j]);
}
inline bool baselineValueOK(float v,bool diagonal){
 return isfinite(v)&&v>=0&&v<=3.6f
     &&(diagonal?v>=NORMAL_MIN_DIAG:v<CAL_MAX_V);
}
inline bool validBaseline(const Matrix &m){
 for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)
  if(!baselineValueOK(m[i][j],i==j))return false;
 return true;
}
inline bool same(const Result&a,const Result&b){
 return a.state==b.state&&(a.state!=FAULT||(a.mask==b.mask&&a.tower==b.tower));
}
inline Result classify(const Matrix &m,const Matrix &base){
 Result r; float maxCross=0;
 for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++){
  if(!isfinite(m[i][j])||m[i][j]<0||m[i][j]>3.65f)return r;
  if(i==j){if(m[i][i]<FAULT_MIN_DIAG)return r;}
  else maxCross=fmaxf(maxCross,corrected(m,base,i,j));
 }
 if(maxCross<NO_SHORT_V){
  for(uint8_t i=0;i<N;i++)
    if(m[i][i]<NORMAL_MIN_DIAG||m[i][i]<base[i][i]-DIAG_TOL_V)return r;
  r.state=NORMAL;r.error=maxCross;return r;
 }
 float best=INFINITY,second=INFINITY;
 for(uint8_t mask=1;mask<16;mask++)if(count(mask)>=2)
 for(uint8_t t=1;t<=TOWERS;t++){
  float e=0;
  for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)if(i!=j)
   e=fmaxf(e,fabsf(corrected(m,base,i,j)-expectedCoupling(base,mask,t,i,j)));
  if(e<best){second=best;best=e;r.mask=mask;r.tower=t;}
  else if(e<second)second=e;
 }
 r.error=best;r.margin=second-best;
 if(best>MAX_ERROR_V||r.margin<MIN_MARGIN_V){r.mask=0;r.tower=0;return r;}
 // Diagonal sanity check: compare measured active branches only within usable ADC range.
 for(uint8_t i=0;i<N;i++){
   float est=predict(r.mask,r.tower,i,i);
   if(est<2.60f && fabsf(m[i][i]-est)>DIAG_TOL_V){r.mask=0;r.tower=0;return r;}
   if(est>=2.60f && m[i][i]<2.10f){r.mask=0;r.tower=0;return r;}
 }
 r.state=FAULT;
 float sumV=0,sumI=0,sourceI=0,sumNorm=0;uint8_t samples=0,rows=0;
 for(uint8_t i=0;i<N;i++)if(has(r.mask,i)){
  float rowI=0;rows++;
  for(uint8_t j=0;j<N;j++)if(i!=j&&has(r.mask,j)){
   // Active fault voltages are inside the ADC range; do not subtract
   // the clipped zero reading when estimating physical voltage/current.
   float v=fmaxf(0,m[i][j]-LOW_V[j]);
   // current estimate through RS; ROUT is included in coupling if configured.
   float ii=v/(RS[j]+ROUT[j])*1000;
   sumV+=v;sumI+=ii;rowI+=ii;sumNorm+=v/(HIGH_V[i]-LOW_V[j]);samples++;
  }
  sourceI+=rowI;
 }
 r.sense=sumV/samples;r.returnMA=sumI/samples;r.sourceMA=sourceI/rows;
 // Nominal continuous estimate for equal Rs/RL; discrete tower uses full model above.
 float norm=sumNorm/samples;
 if(norm>0)r.estimatedKM=KM_PER_TOWER*(1500.0f/470.0f)*(1.0f/(count(r.mask)*norm)-1.0f);
 return r;
}
struct Confirmation {
 Result pending, confirmed;
 uint8_t streak=0; bool valid=false;
 void reset(){streak=0;valid=false;pending=Result();confirmed=Result();}
 bool push(const Result &r){
  if(!streak||!same(pending,r)){streak=1;pending=r;}
  else {pending=r;if(streak<CONFIRM_SCANS)streak++;}
  if(streak<CONFIRM_SCANS)return false;
  bool changed=!valid||!same(confirmed,r);
  confirmed=r;valid=true;return changed;
 }
 bool ready()const{return valid&&streak>=CONFIRM_SCANS;}
};
}
