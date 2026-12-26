#pragma once
#include "esphome/components/array_bus/frame.h"
#include <algorithm>
#include <cmath>
namespace britton {
// Separate delay search, sample history and adaptive coefficients per speaker.
struct EchoPath {
  static constexpr int TAPS=512;
  // Search 0..80 ms of reference history in slices to limit worst-case CPU.
  // Keep two ms ahead of the strongest path for earlier reflections.
  static constexpr int SEARCH=1280, RING=2048, LEAD=32;
  // During slip recovery, give the 1 ms around the direct path extra
  // adaptation weight. Include this same weight in the NLMS denominator.
  static constexpr int LOCAL=16;
  static constexpr float EXTRA=12.f;
  int local_start=LEAD-LOCAL/2;
  float past[RING]{}, peak=0;
  int write=0, scan=0, best_lag=0, candidate=-1, offset=0;
  bool confirmed=false;
  float w[TAPS]{}, history[2*TAPS]{}, energy=0;
  float estimate=0;

  void reset_filter() {
    std::fill_n(w,TAPS,0.f);
    std::fill_n(history,2*TAPS,0.f);
    energy=estimate=0;
  }
  void discontinuity() {
    reset_filter();
    std::fill_n(past,RING,0.f);
    local_start=LEAD-LOCAL/2;
    confirmed=false; peak=0; scan=write=offset=best_lag=0; candidate=-1;
  }
  float at_lag(int i,int lag) const { return past[(write+RING+i-lag)%RING]; }
  void push(const int16_t *ref) {
    for(int i=0;i<N;i++) past[(write+i)%RING]=ref[i];
  }
  void advance() { write=(write+N)%RING; }
  bool track(const float *mic) {
    confirmed=false;
    float power=1;
    for(int i=0;i<N;i+=2) power+=mic[i]*mic[i];
    for(int lag=scan;lag<scan+64;lag++) {
      float dot=0,den=1;
      for(int i=0;i<N;i+=2) {
        float v=at_lag(i,lag);
        dot+=v*mic[i]; den+=v*v;
      }
      if(den>1e4f && power>1e4f) {
        float score=dot*dot/(power*den);
        if(score>peak) { peak=score; best_lag=lag; }
      }
    }
    bool moved=false;
    scan+=64;
    if(scan==SEARCH) {
      if(peak>.25f && candidate>=0 && std::abs(candidate-best_lag)<=3) {
        confirmed=true;
        int next=std::max(0,best_lag-LEAD);
        if(std::abs(next-offset)>8) {
          offset=next;
          reset_filter();
          moved=true;
        }
        local_start=std::clamp(best_lag-offset-LOCAL/2,0,TAPS-LOCAL);
      }
      candidate=peak>.25f ? best_lag : -1;
      scan=0; peak=0;
    }
    return moved;
  }

  // Translate the impulse response without disturbing the sample history.
  void shift_taps(int delta) {
    if(delta>0) {
      std::copy_backward(w,w+TAPS-1,w+TAPS);
      w[0]=0;
    } else {
      std::copy(w+1,w+TAPS,w);
      w[TAPS-1]=0;
    }
  }

  float predict(int cursor,float sample) {
    float old=history[cursor];
    energy=std::max(0.f,energy+(sample*sample-old*old));
    history[cursor]=history[cursor+TAPS]=sample;
    // Rebase the sliding sum once per turn to bound roundoff on long playbacks.
    if(cursor==0) {
      energy=0;
      for(int j=0;j<TAPS;j++) energy+=history[j]*history[j];
    }
    if(energy==0) return 0;
    // Independent accumulators reduce FPU dependency stalls on the S3.
    static_assert(TAPS%4==0);
    const float *x=history+cursor;
    float a=0,b=0,c=0,d=0;
    for(int j=0;j<TAPS;j+=4) {
      a+=w[j]*x[j];
      b+=w[j+1]*x[j+1];
      c+=w[j+2]*x[j+2];
      d+=w[j+3]*x[j+3];
    }
    return (a+b)+(c+d);
  }
  float local_energy(int cursor) const {
    const float *x=history+cursor+local_start;
    float sum=0;
    for(int i=0;i<LOCAL;i++) sum+=x[i]*x[i];
    return sum;
  }
  void adapt(int cursor,float step,bool recovering) {
    if(energy==0) return;
    const float *x=history+cursor;
    for(int j=0;j<TAPS;j+=4) {
      w[j]+=step*x[j];
      w[j+1]+=step*x[j+1];
      w[j+2]+=step*x[j+2];
      w[j+3]+=step*x[j+3];
    }
    if(recovering) {
      float extra=step*EXTRA;
      for(int j=local_start;j<local_start+LOCAL;j++) w[j]+=extra*x[j];
    }
  }
};

// 45 mm triangle: maximum direct-path time difference is ~2.1 samples.
// Align each side to the rear mic, using a short history across block boundaries.
struct FrontEnd {
  float x[3][N+8]{}, dc[3]{}, gain=1, gate=0, floor=24;
  int shift[3]{};
  float delay[4][N]{};
  int block=0;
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
  EchoPath left,right;
  int cursor=0, hold=0, recovery_blocks=0;
  float residual=0, predicted_power=0;
  bool locked=false;

  void reset_detector() {
    predicted_power=residual=0;
    hold=recovery_blocks=0; locked=false;
  }
  void discontinuity() {
    left.discontinuity();
    right.discontinuity();
    reset_detector();
    cursor=0;
  }
  // A common one-sample slip moves the entire learned stereo response. Only
  // release the double-talk guard if that change explains the mic on its own.
  void recover_slip(const float *mic,float *clean) {
    if(recovery_blocks) --recovery_blocks;
    if(predicted_power<100 || (!hold && residual<.45f*predicted_power)) return;
    float power=0, same=0, earlier=0, later=0;
    for(int i=1;i<N-1;i++) {
      float a=mic[i]-(mic[i+1]-clean[i+1]);
      float b=mic[i]-(mic[i-1]-clean[i-1]);
      earlier+=a*a; later+=b*b;
      power+=mic[i]*mic[i]; same+=clean[i]*clean[i];
    }
    float best=std::min(earlier,later);
    // Require at least 75% of the block power explained AND a fourfold
    // error improvement. This also works while the initial lock is forming.
    if(power<100*N || best>=.25f*power || best>=.25f*same) return;
    int delta=earlier<later ? -1 : 1;
    left.shift_taps(delta);
    right.shift_taps(delta);
    // Use the aligned estimate for this block too. Walk away from the
    // source so the next prediction (mic - clean) is still intact.
    for(int i=delta>0 ? N-1 : 0;i>=0 && i<N;i-=delta) {
      int j=i-delta;
      clean[i]=(j>=0 && j<N) ? mic[i]-(mic[j]-clean[j]) : mic[i];
    }
    residual=best/(N-2);
    hold=0;
    recovery_blocks=200;  // Track fractional timing for up to two seconds.
  }
  // At the end of a delay scan, check whether the two confirmed peaks
  // jointly explain the current mic block. Project onto the left reference,
  // then the part of the right reference independent of it. This prevents
  // counting identical or opposite-phase playback twice.
  bool echo_dominates(const float *mic) const {
    if(!left.confirmed && !right.confirmed) return false;
    float ll=1,rr=1,lr=0,ml=0,mr=0,mm=1;
    for(int i=0;i<N;i++) {
      float l=left.confirmed ? left.at_lag(i,left.best_lag) : 0.f;
      float r=right.confirmed ? right.at_lag(i,right.best_lag) : 0.f;
      ll+=l*l; rr+=r*r; lr+=l*r;
      ml+=mic[i]*l; mr+=mic[i]*r; mm+=mic[i]*mic[i];
    }
    float common=lr/ll;
    float independent=rr-common*lr;
    float explained=ml*ml/ll;
    if(independent>.001f*rr) {
      float dot=mr-common*ml;
      explained+=dot*dot/independent;
    }
    return mm>1e4f && explained>.80f*mm;
  }
  // Two-input NLMS. Both paths predict the SAME microphone sample before
  // either path learns. Joint normalization also handles identical L/R audio.
  float cancel(float near,float l,float r) {
    cursor=(cursor+EchoPath::TAPS-1)%EchoPath::TAPS;
    left.estimate=left.predict(cursor,l);
    right.estimate=right.predict(cursor,r);
    float predicted=left.estimate+right.estimate;
    float energy=left.energy+right.energy;
    float e=near-predicted;
    predicted_power+=.01f*(predicted*predicted-predicted_power);
    residual+=.01f*(e*e-residual);
    if(predicted_power>100 && residual<.15f*predicted_power) locked=true;
    if(hold) --hold;
    if(locked && predicted_power>100 && residual>predicted_power*.65f) hold=480;
    if(!hold && energy>1e5f && std::abs(e)<3.f*std::sqrt(energy/EchoPath::TAPS)+300) {
      if(recovery_blocks)
        energy+=EchoPath::EXTRA*(left.local_energy(cursor)+right.local_energy(cursor));
      float step=.20f*e/(energy+1e6f);
      left.adapt(cursor,step,recovery_blocks!=0);
      right.adapt(cursor,step,recovery_blocks!=0);
    }
    return e;
  }
  void process(const int32_t *pair,const int32_t *third,const StereoBlock &ref,int16_t *out) {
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
    left.push(ref.left);
    right.push(ref.right);
    float clean[N], for_left[N], for_right[N];
    float *mic=delay[block];
    for(int i=0;i<N;i++) {
      clean[i]=cancel(mic[i],left.at_lag(i,left.offset),right.at_lag(i,right.offset));
      // Remove only the other speaker's prediction from each lag search.
      // A strong path can otherwise bury a quiet path outside its window.
      for_left[i]=mic[i]-right.estimate;
      for_right[i]=mic[i]-left.estimate;
    }
    recover_slip(mic,clean);
    bool moved_left=left.track(for_left);
    bool moved_right=right.track(for_right);
    // Clock acquisition can look like double talk. Resume learning when
    // stable echo peaks explain the mic, retaining both learned paths.
    if(moved_left || moved_right || (hold && echo_dominates(mic)))
      reset_detector();
    float power=0;
    for(int i=0;i<N;i++) {
      float voice=0;
      for(int c=0;c<3;c++) voice+=x[c][i+5+shift[c]];
      mic[i]=voice/3;
      power+=clean[i]*clean[i];
    }
    left.advance();
    right.advance();
    block=(block+1)%4;
    float rms=std::sqrt(power/N);
    floor+= (rms<floor ? .12f : .0005f)*(rms-floor);
    float target=std::clamp(2800.f/(1+rms),.02f,8.f);
    gain+=(target<gain ? .75f : .02f)*(target-gain);
    // Don't boost the residual as the clock settles. Leave gain control
    // active during double talk and when playback is absent.
    if(recovery_blocks && locked && !hold && predicted_power>100 && residual<.40f*predicted_power)
      gain=std::min(gain,1.f);
    float next=rms>std::max(12.f,1.7f*floor) ? 1.f : .18f;
    for(int i=0;i<N;i++) {
      gate+=(next-gate)*(next>gate ? .05f : .001f);
      out[i]=int16_t(std::clamp(clean[i]*gain*gate,-32767.f,32767.f));
    }
  }
};
}
