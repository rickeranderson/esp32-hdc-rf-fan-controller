#pragma once
#include "esphome/components/array_bus/frame.h"
#include <algorithm>
#include <cmath>
namespace britton {
// 45 mm triangle: maximum direct-path time difference is ~2.1 samples.
// Align each side to the rear mic, using a short history across block boundaries.
struct FrontEnd {
  float x[3][N+8]{}, dc[3]{}, gain=1, gate=0, floor=24;
  int shift[3]{};
  float delay[3][N]{};
  int block=0;
  static constexpr int TAPS=512;
  float w[TAPS]{}, history[2*TAPS]{}, energy=0;
  int cursor=0;
  void align(int c) {
    float best=0;
    int lag=0;
    for(int k=-2;k<=2;k++) {
      float sum=0,a=1,b=1;
      for(int i=8;i<N;i++) {
        float l=x[0][i], r=x[c][i+k];
        sum+=l*r; a+=l*l; b+=r*r;
      }
      float score=sum/std::sqrt(a*b);
      if(score>best) { best=score; lag=k; }
    }
    if(best>0.48f) shift[c]=lag;
  }
  // Normalized LMS on a mono reference. Keep 30 ms of near-end delay
  // to allow for transfer latency. A residual echo is still possible.
  float cancel(float near, float ref) {
    cursor=(cursor+TAPS-1)%TAPS;
    float old=history[cursor];
    energy=std::max(0.f,energy+ref*ref-old*old);
    history[cursor]=history[cursor+TAPS]=ref;
    float predicted=0;
    for(int j=0;j<TAPS;j++) predicted+=w[j]*history[cursor+j];
    float e=near-predicted;
    if(energy>1e5f && std::abs(e)<3.f*std::sqrt(energy/TAPS)+300) {
      float step=.12f*e/(energy+1e6f);
      for(int j=0;j<TAPS;j++) w[j]+=step*history[cursor+j];
    }
    return e;
  }
  void process(const int32_t *pair,const int32_t *third,const int16_t *ref,int16_t *out) {
    for(int c=0;c<3;c++) {
      std::copy_n(x[c]+N,8,x[c]);
      for(int i=0;i<N;i++) {
        int32_t raw=c==2 ? third[2*i] : pair[2*i+c];
        float v=float(raw>>12);
        dc[c]+=.025f*(v-dc[c]);
        x[c][8+i]=v-dc[c];
      }
    }
    align(1); align(2);
    float clean[N], power=0;
    for(int i=0;i<N;i++) {
      float voice=0;
      for(int c=0;c<3;c++) voice+=x[c][i+5+shift[c]];
      clean[i]=cancel(delay[block][i],ref[i]);
      delay[block][i]=voice/3;
      power+=clean[i]*clean[i];
    }
    block=(block+1)%3;
    float rms=std::sqrt(power/N);
    floor+= (rms<floor ? .12f : .0005f)*(rms-floor);
    float target=std::clamp(2800.f/(1+rms),.02f,8.f);
    gain+=(target<gain ? .75f : .02f)*(target-gain);
    float next=rms>std::max(12.f,1.7f*floor) ? 1.f : .18f;
    for(int i=0;i<N;i++) {
      gate+=(next-gate)*(next>gate ? .05f : .001f);
      out[i]=int16_t(std::clamp(clean[i]*gain*gate,-32767.f,32767.f));
    }
  }
};
}
