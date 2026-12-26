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
  float delay[4][N]{};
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
  // Search 0..80 ms of reference history in slices to limit worst-case CPU.
  // Keep two ms ahead of the strongest path for earlier reflections.
  static constexpr int SEARCH=1280, RING=2048;
  float past[RING]{}, peak=0;
  int write=0, scan=0, best_lag=0, candidate=-1, offset=0;
  float residual=0, predicted_power=0;
  int hold=0;
  bool locked=false;
  void reset_filter() {
    std::fill_n(w,TAPS,0.f);
    std::fill_n(history,2*TAPS,0.f);
    energy=predicted_power=residual=0;
    hold=0; locked=false;
  }
  void discontinuity() {
    reset_filter();
    std::fill_n(past,RING,0.f);
    peak=0; scan=offset=0; candidate=-1;
  }
  void track(const float *mic,const int16_t *ref) {
    for(int i=0;i<N;i++) past[(write+i)%RING]=ref[i];
    float power=1;
    for(int i=0;i<N;i+=2) power+=mic[i]*mic[i];
    for(int lag=scan;lag<scan+64;lag++) {
      float dot=0,den=1;
      for(int i=0;i<N;i+=2) {
        float v=past[(write+RING+i-lag)%RING];
        dot+=v*mic[i]; den+=v*v;
      }
      if(den>1e4f && power>1e4f) {
        float score=dot*dot/(power*den);
        if(score>peak) { peak=score; best_lag=lag; }
      }
    }
    scan+=64;
    if(scan==SEARCH) {
      if(peak>.25f && candidate>=0 && std::abs(candidate-best_lag)<=3) {
        int next=std::max(0,best_lag-32);
        if(std::abs(next-offset)>8 || (hold && peak>.80f)) { offset=next; reset_filter(); }
      }
      candidate=peak>.25f ? best_lag : -1;
      scan=0; peak=0;
    }
  }
  // Normalized LMS. Freeze updates during likely double talk once converged.
  float cancel(float near, float ref) {
    cursor=(cursor+TAPS-1)%TAPS;
    float old=history[cursor];
    energy=std::max(0.f,energy+ref*ref-old*old);
    history[cursor]=history[cursor+TAPS]=ref;
    float predicted=0;
    for(int j=0;j<TAPS;j++) predicted+=w[j]*history[cursor+j];
    float e=near-predicted;
    predicted_power+=.01f*(predicted*predicted-predicted_power);
    residual+=.01f*(e*e-residual);
    if(predicted_power>100 && residual<.15f*predicted_power) locked=true;
    if(hold) --hold;
    if(locked && predicted_power>100 && residual>predicted_power*.65f) hold=480;
    if(!hold && energy>1e5f && std::abs(e)<3.f*std::sqrt(energy/TAPS)+300) {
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
    track(delay[block],ref);
    float clean[N], power=0;
    for(int i=0;i<N;i++) {
      float voice=0;
      for(int c=0;c<3;c++) voice+=x[c][i+5+shift[c]];
      clean[i]=cancel(delay[block][i],past[(write+RING+i-offset)%RING]);
      delay[block][i]=voice/3;
      power+=clean[i]*clean[i];
    }
    write=(write+N)%RING;
    block=(block+1)%4;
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
