#pragma once
#include "esphome/components/array_bus/frame.h"
#include <atomic>
#include <algorithm>
#include <cmath>

namespace britton {
struct StereoSample { float left, right; };

// 63-tap windowed sinc, 7 kHz cutoff. Compute only every third output.
struct Decimator {
  static constexpr int K=63;
  float coef[K]{};
  StereoSample buf[2*K]{};
  int pos=0, phase=0;
  Decimator() {
    constexpr float pi=3.14159265f;
    float sum=0;
    for(int j=0;j<K;j++) {
      int i=j-K/2;
      float sinc=i ? std::sin(7*pi*i/24)/(pi*i) : 7.f/24;
      sum+=coef[j]=sinc*(.54f-.46f*std::cos(2*pi*j/(K-1)));
    }
    for(float &v:coef) v/=sum;
  }
  void reset() {
    pos=phase=0;
    std::fill_n(buf,2*K,StereoSample{});
  }
  bool feed(float left,float right,StereoSample &result) {
    pos=pos ? pos-1 : K-1;
    buf[pos]=buf[pos+K]={left,right};
    if(++phase<3) return false;
    phase=0;
    result={};
    for(int i=0;i<K;i++) {
      result.left+=buf[pos+i].left*coef[i];
      result.right+=buf[pos+i].right*coef[i];
    }
    return true;
  }
};

// One producer (I2S) and one consumer (SPI). Never read a partial reference
// frame. A discontinuity invalidates the FIFO and restarts the fill controller.
// Recover the playback crystal rate relative to the DSP block cadence.
// Each observation is the DMA sample position extrapolated to READY time.
// Difference consecutive one-second averages to reject interrupt jitter.
struct ClockMatch {
  unsigned count=0, origin=0;
  bool initialized=false, first=false;
  float sum=0, previous=0, rate=0;
  void observe(unsigned sample, int delta_us) {
    first=false;
    if(count==0) origin=sample;
    float diff=float(int32_t(sample-origin-count*N))+.016f*delta_us;
    sum+=diff;
    if(++count%100==0) {
      float mean=sum*.01f;
      if(count>100) {
        first=!initialized; initialized=true;
        float estimate=std::clamp((mean-previous)*62.5f,-400.f,400.f);
        rate+=(estimate-rate)*(first ? 1.f : .25f);
      }
      previous=mean;
      sum=0;
      if(count==100000) { count=0; }
    }
  }
};
struct Reference {
  static constexpr unsigned CAP=1024, TARGET=2*N;
  // One slot per stereo pair. Both channels always use the same time base.
  StereoSample data[CAP]{};
  std::atomic<unsigned> head{0}, tail{0}, epoch{0}, overflow{0};
  unsigned seen=0, underrun=0, fill=0;
  bool primed=false;
  float phase=0, ppm=0, catchup=0;
  unsigned baseline=0;
  ClockMatch clock;
  void push(StereoSample x) {
    unsigned h=head.load();
    if(h-tail.load()>=CAP) { ++overflow; ++epoch; return; }
    data[h%CAP]=x;
    head.store(h+1);
  }
  void flush() {
    seen=epoch.load();
    tail.store(head.load());
    primed=false;
    phase=ppm=catchup=0; clock={};
  }
  bool read(StereoBlock &out, unsigned position=0, int delta_us=0) {
    if(seen!=epoch.load()) flush();
    unsigned t=tail.load();
    fill=head.load()-t;
    if(!primed && fill<TARGET) return false;
    if(fill<N+2 || fill>4*N) { ++underrun; flush(); return false; }
    if(!primed) baseline=fill;
    primed=true;
    clock.observe(position,delta_us);
    // Only trim near the guard bands. Quantized fill is not a clock.
    if(clock.first) catchup=clock.rate*199;
    float adjust=std::clamp(catchup,-100.f,100.f);
    catchup-=adjust;
    ppm=clock.rate+adjust+(fill<baseline-64 ? -100 : fill>baseline+64 ? 100 : 0);
    for(int i=0;i<N;i++) {
      const auto &a=data[t%CAP], &b=data[(t+1)%CAP];
      auto interpolate=[this](float x,float y) {
        return int16_t(std::clamp(x+phase*(y-x),-32767.f,32767.f));
      };
      out.left[i]=interpolate(a.left,b.left);
      out.right[i]=interpolate(a.right,b.right);
      phase+=1.f+ppm*.000001f;
      unsigned step=unsigned(phase);
      t+=step; phase-=step;
    }
    tail.store(t);
    return true;
  }
};
}
