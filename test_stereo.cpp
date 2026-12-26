// Host regression for the full stereo path. The mic signal is an echo only,
// identical at all three ports, so alignment cannot mask a lost channel.
#include "components/array_dsp/frontend.h"
#include "components/array_link/reference.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
using namespace britton;

enum class Input { Stereo, Left, Right, Mono, Opposite };

static void trial(Input mode,int extra_delay,int ppm,float left_gain=1,float right_gain=1) {
  constexpr int blocks=1400;
  std::mt19937 rng(42);
  Decimator filter;
  std::vector<StereoSample> audio((blocks+2)*N);
  for(auto &pair:audio) {
    for(int k=0;k<3;k++) {
      float l=int(rng()%8001)-4000, r=int(rng()%8001)-4000;
      if(mode==Input::Left) r=0;
      if(mode==Input::Right) l=0;
      if(mode==Input::Mono) r=l;
      if(mode==Input::Opposite) r=-l;
      bool ready=filter.feed(l,r,pair);
      assert(ready==(k==2));
    }
  }

  const double rate=1.+ppm*1e-6;
  auto echo=[&](int i,bool right) {
    if(i<0) return 0.f;
    double t=i*rate;
    int pos=int(t);
    const auto &a=audio.at(pos), &b=audio.at(pos+1);
    float f=float(t-pos);
    return right ? a.right+f*(b.right-a.right) : a.left+f*(b.left-a.left);
  };
  FrontEnd dsp,baseline;
  Reference q;
  Frame wire{};
  StereoBlock silence{};
  int32_t pair[2*N]{},third[2*N]{};
  int16_t out[N]{},discard[N]{};
  int sent=0;
  double before=0,after=0;
  for(int k=0;k<blocks;k++) {
    for(int j=0;j<N;j++) {
      int i=k*N+j-32; // Left path at 2 ms, right delayed independently.
      int mic=int(.2f*(left_gain*echo(i,false)+right_gain*echo(i-extra_delay,true)));
      pair[2*j]=pair[2*j+1]=third[2*j]=mic*4096;
    }
    dsp.process(pair,third,wire.audio,out);
    baseline.process(pair,third,silence,discard);
    if(k>=blocks-250) {
      // Average the pre-AGC smoothed residual powers over the final 2.5 s.
      before+=baseline.residual;
      after+=dsp.residual;
    }
    double position=(k+1)*N*rate;
    int end=int(position)/16*16;
    while(sent<end) q.push(audio.at(sent++));
    int us=int(std::round((position-end)*62.5/rate));
    bool have=q.read(wire.audio,end,us);
    assert(have || k<2);
    wire.seal(have ? REF : SILENT,k*N);
    assert(wire.valid(have ? REF : SILENT));
  }
  double db=10*std::log10((before+1)/(after+1));
  std::printf("mode=%d gains=%.3f/%.3f path delta=%d samples drift=%d ppm offsets=%d/%d reduction=%.2f dB\n",
              int(mode),left_gain,right_gain,extra_delay,ppm,dsp.left.offset,dsp.right.offset,db);
  assert(!q.overflow && !q.underrun && before>0);
  assert(std::isfinite(db) && db>(ppm ? 10 : 20));
  if(extra_delay>EchoPath::TAPS)
    assert(std::abs(dsp.right.offset-dsp.left.offset-extra_delay)<=3);
  dsp.discontinuity();
  assert(!dsp.left.energy && !dsp.right.energy && !dsp.hold && !dsp.locked && !dsp.recovery_blocks);
  assert(!dsp.left.offset && !dsp.right.offset);
  assert(dsp.cancel(0,1000,-2000)==0);
}

int main() {
  // This case fails with a downmixed reference even if the two delays are close.
  trial(Input::Stereo,4,0);
  trial(Input::Stereo,640,0); // distinct windows, farther apart than one filter
  // The stronger speaker alone can produce a misleadingly low residual.
  // Require the quieter speaker to find its own window in either direction.
  for(float weak:{.25f,.125f}) {
    trial(Input::Stereo,640,0,1,weak);
    trial(Input::Stereo,640,0,weak,1);
  }
  trial(Input::Stereo,0,50);
  trial(Input::Stereo,4,50);
  trial(Input::Stereo,4,-50);
  trial(Input::Left,0,0);
  trial(Input::Right,0,0);
  trial(Input::Mono,4,0);
  trial(Input::Opposite,4,0);
}
