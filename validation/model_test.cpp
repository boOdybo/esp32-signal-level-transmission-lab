#include "../06_Transmission_Lab_V2_0/FaultModel.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace Lab;
void make(Matrix &m,uint8_t mask,uint8_t tower) {
 for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)m[i][j]=predict(mask,tower,i,j);
}
int main(){
 Matrix baseline={},m={};make(baseline,0,0);
 // Simulate the ADC's clipped high diagonal (not used for distance matching).
 for(uint8_t i=0;i<N;i++)baseline[i][i]=3.05f;
 assert(validBaseline(baseline));
 memcpy(m,baseline,sizeof(m));assert(classify(m,baseline).state==NORMAL);
 unsigned total=0,noisy=0;float minMargin=10;
 for(uint8_t mask=1;mask<16;mask++)if(count(mask)>=2)for(uint8_t t=1;t<=4;t++){
   make(m,mask,t);
   for(uint8_t i=0;i<N;i++)m[i][i]=fminf(m[i][i],3.05f);
   auto r=classify(m,baseline);
   assert(r.state==FAULT && r.mask==mask && r.tower==t);
   assert(fabsf(r.estimatedKM-2*t)<0.0001f);
   assert(r.margin>=MIN_MARGIN_V);
   minMargin=fminf(minMargin,r.margin);total++;
   // Deterministic +/- 8mV perturbation of coupling readings.
   for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)if(i!=j&&m[i][j]>0.1f)m[i][j]+=((i+j)%2?1:-1)*.008f;
   r=classify(m,baseline);assert(r.state==FAULT&&r.mask==mask&&r.tower==t);noisy++;
 }
 // Unknown, not a fabricated nearest fault: multiple disjoint groups.
 make(m,3,1);Matrix other={};make(other,12,4);
 for(uint8_t i=2;i<N;i++)for(uint8_t j=2;j<N;j++)m[i][j]=other[i][j];
 assert(classify(m,baseline).state==UNKNOWN);
 // Invalid LOW diagonal.
 memcpy(m,baseline,sizeof(m));m[0][0]=0;assert(classify(m,baseline).state==UNKNOWN);
 // Midpoint between adjacent valid 4-wire locations must be rejected (ambiguity).
 Matrix a={},b={};make(a,15,3);make(b,15,4);
 for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)m[i][j]=(a[i][j]+b[i][j])/2;
 assert(classify(m,baseline).state==UNKNOWN);
 // Reject calibration with a short.
 make(m,3,4);assert(!validBaseline(m));
 Confirmation c;Result n;n.state=NORMAL;
 assert(!c.push(n)&&!c.ready());assert(!c.push(n)&&!c.ready());assert(c.push(n)&&c.ready());
 make(m,5,2);auto f=classify(m,baseline);
 assert(!c.push(f)&&!c.ready());assert(!c.push(f)&&!c.ready());assert(c.push(f)&&c.ready());
 assert(c.confirmed.mask==5&&c.confirmed.tower==2);c.reset();assert(!c.ready());
 // User-reported full matrix and simple clipping model.
 Matrix floorBase={};
 for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)
  floorBase[i][j]=i==j?3.139f:.142f;
 assert(validBaseline(floorBase));
 memcpy(m,floorBase,sizeof(m));assert(classify(m,floorBase).state==NORMAL);
 unsigned clipped=0,clippedNoisy=0;
 for(uint8_t mask=1;mask<16;mask++)if(count(mask)>=2)for(uint8_t t=1;t<=TOWERS;t++){
  make(m,mask,t);
  for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)
   m[i][j]=fminf(3.139f,fmaxf(.142f,m[i][j]));
  assert(!validBaseline(m));
  auto r=classify(m,floorBase);
  assert(r.state==FAULT&&r.mask==mask&&r.tower==t);
  assert(fabsf(r.estimatedKM-2*t)<0.0001f);
  clipped++;
  for(uint8_t i=0;i<N;i++)for(uint8_t j=0;j<N;j++)
   if(i!=j&&has(mask,i)&&has(mask,j))m[i][j]+=((i+j)%2?1:-1)*.008f;
  r=classify(m,floorBase);
  assert(r.state==FAULT&&r.mask==mask&&r.tower==t);clippedNoisy++;
 }
 memcpy(m,floorBase,sizeof(m));m[0][1]=.201f;assert(!validBaseline(m));
 printf("PASS: reported 3.139/0.142 V baseline, %u clipped fault models, %u clipped noisy models; all real model shorts rejected during calibration.\n",clipped,clippedNoisy);
 printf("PASS: normal + %u ideal fault models, %u noisy (+/-8 mV) fault models.\n",total,noisy);
 printf("PASS: ambiguous, disjoint fault, bad ADC, baseline rejection, confirmation.\n");
 printf("Minimum theoretical model margin: %.2f mV.\n",minMargin*1000);
}
