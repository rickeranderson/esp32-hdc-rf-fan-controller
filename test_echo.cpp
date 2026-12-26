#include "components/array_dsp/frontend.h"
#include "components/array_link/reference.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
using namespace britton;

// Independent playback crystal. A receives DMA bursts of 16 decimated samples.
// B receives the previous transaction's reference, with an extra 10 ms delay.
static double trial(int ms,int drift,bool match,bool slip=false) {
  constexpr int blocks=1400;
  std::vector<float> source((blocks+12)*N);
  std::mt19937 rng(937);
  for(float &v:source) v=int(rng()%8001)-4000;
  FrontEnd dsp;
  Reference q;
  double before=0,after=0,residual=0;
  int32_t a[N*2]{},b[N*2]{};
  StereoBlock ref{};
  int16_t out[N]{};
  int sent=0;
  double ratio=1.+drift*1e-6;
  for(int k=0;k<blocks;k++) {
    for(int j=0;j<N;j++) {
      double t=(k*N+j-ms*16)*ratio;
      int pos=int(std::max(t,0.));
      float v=t<0 ? 0 : slip ? source[pos] : source[pos]+(t-pos)*(source[pos+1]-source[pos]);
      int sample=int(v*.4f);
      a[2*j]=a[2*j+1]=b[2*j]=sample*4096;
      if(k>=blocks-250) before+=sample*sample;
    }
    dsp.process(a,b,ref,out);
    if(k>=blocks-250) {
      residual+=N*dsp.residual;
      for(float v:out) after+=v*v;
    }
    int end=int((k+1)*N*ratio)/16*16;
    while(sent<end) { q.push({source[sent],source[sent]}); ++sent; }
    if(match) {
      int us=int(std::round(((k+1)*N*ratio-end)*62.5/ratio));
      if(!q.read(ref,end,us+(k%7-3)*5)) ref={};
    } else {
      // Same start latency as matched FIFO, then nominal rate only.
      const int start=drift<0 ? 2 : 1;
      if(k>=start) for(int j=0;j<N;j++) ref.left[j]=ref.right[j]=int16_t(source[(k-start)*N+j]);
    }
  }
  if(match) assert(!q.underrun && !q.overflow);
  double db=10*std::log10((before+1)/(after+1));
  double pre=10*std::log10((before+1)/(residual+1));
  std::printf("echo=%dms drift=%dppm matched=%d slip=%d offset=%d pre-AGC=%.2f dB output=%.2f dB\n",
              ms,drift,match,slip,dsp.left.offset,pre,db);
  if(slip) assert(pre>9);  // Gain limiting alone cannot pass this test.
  return db;
}

// After learning two independent paths, shift both by a sample and then
// mix in an unrelated near-end signal while recovery is still active.
static void jump_and_double_talk(int delta) {
  constexpr int jump=500, talk=jump+15, blocks=talk+30;
  std::mt19937 rng(42);
  std::vector<int16_t> l(blocks*N),r(blocks*N),voice(blocks*N);
  for(int i=0;i<blocks*N;i++) {
    l[i]=int(rng()%8001)-4000;
    r[i]=int(rng()%8001)-4000;
    if(i>=talk*N) voice[i]=int(rng()%5001)-2500;
  }
  FrontEnd dsp;
  StereoBlock ref{};
  int32_t pair[2*N]{},third[2*N]{};
  int16_t out[N]{};
  double vv=0,oo=0,vo=0;
  for(int k=0;k<blocks;k++) {
    for(int j=0;j<N;j++) {
      int i=k*N+j;
      ref.left[j]=l[i]; ref.right[j]=r[i];
      int t=i-(k>=jump ? delta : 0);
      int mic=t<96 ? 0 : l[t-32]/4+r[t-96]/5+voice[i];
      pair[2*j]=pair[2*j+1]=third[2*j]=mic*4096;
    }
    dsp.process(pair,third,ref,out);
    if(k==jump-1) assert(dsp.locked && !dsp.recovery_blocks);
    if(k==jump+6) { // Four blocks of mic delay plus two blocks to recover.
      assert(dsp.recovery_blocks && !dsp.hold);
      assert(dsp.residual<.05f*dsp.predicted_power);
    }
    if(k>=talk+6) {
      assert(dsp.hold && dsp.recovery_blocks);
      for(int j=0;j<N;j++) {
        double v=voice[(k-4)*N+j-3]; // Mic delay and alignment lookahead.
        vv+=v*v; oo+=double(out[j])*out[j]; vo+=v*out[j];
      }
    }
  }
  assert(oo>.5*vv && vo>.90*std::sqrt(vv*oo));
  dsp.discontinuity();
  assert(!dsp.recovery_blocks && !dsp.hold && !dsp.locked);
}

int main() {
  Reference q;
  StereoBlock frame{};
  for(int i=0;i<2*N;i++) q.push({float(i),float(-i)});
  assert(q.read(frame) && frame.left[159]==159 && frame.right[159]==-159);
  assert(!q.read(frame) && q.underrun==1);
  for(unsigned i=0;i<Reference::CAP+1;i++) q.push({10,0});
  assert(q.overflow && !q.read(frame));
  for(int i=0;i<2*N;i++) q.push({0,23});
  ++q.epoch;
  assert(!q.read(frame));
  for(int f:{1000,11000}) {
    Decimator d;
    StereoSample v{};
    float p=0;
    for(int i=0;i<4800;i++)
      if(d.feed(std::sin(6.2831853*i*f/48000),0,v) && i>=300) {
        assert(v.right==0);
        p+=v.left*v.left;
      }
    assert(f==1000 ? p>700 : p<.1f);
  }
  FrontEnd echo;
  for(int i=0;i<45000;i++) echo.cancel(500,1000,1000);
  assert(echo.locked);
  for(int i=0;i<80;i++) echo.cancel(500+(i%2?2500:-2500),1000,1000);
  assert(echo.hold);
  for(int ms:{2,8,11,12,20,40}) assert(trial(ms,0,true)>12);
  for(int ppm:{-50,50}) {
    auto raw=trial(2,ppm,false);
    auto fixed=trial(2,ppm,true);
    assert(fixed>raw+3 && fixed>6);
    assert(trial(2,ppm,true,true)>8);
  }
  for(int delta:{-1,1}) jump_and_double_talk(delta);
}
