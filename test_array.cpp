#include "components/array_dsp/frontend.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace britton;

int main() {
  Frame f{};
  f.seal(MIC,25);
  assert(f.valid(MIC) && !f.valid(REF));
  f.audio.left[14]++;
  assert(!f.valid(MIC));
  f.audio.right[N-1]=42;
  f.seal(REF,160);
  assert(f.valid(REF) && !f.valid(MIC));
  f.audio.right[N-1]++;
  assert(!f.valid(REF));
  f.seal(MIC,26);
  assert(f.audio.right[N-1]==0 && f.audio.left[14]==1);
  f.seal(SILENT,320);
  assert(f.valid(SILENT) && !f.audio.left[14] && !f.audio.right[N-1]);
  assert(!f.valid(MIC));

  FrontEnd dsp;
  int32_t pair[2*N]{},third[2*N]{};
  StereoBlock ref{};
  int16_t out[N]{};
  dsp.process(pair,third,ref,out);
  for(auto v:out) assert(!v);
  std::mt19937 rng(1234);
  int samples[N+4];
  for(auto &s:samples) s=int(rng()%2001)-1000;
  for(int i=0;i<N;i++){
    pair[2*i]=samples[i+2]*4096;
    pair[2*i+1]=samples[i]*4096;
    third[2*i]=samples[i+3]*4096;
  }
  for(int n=0;n<6;n++) dsp.process(pair,third,ref,out);
  assert(dsp.shift[1]==2 && dsp.shift[2]==-1);
  assert(*std::max_element(out,out+N)>200);
  FrontEnd echo;
  float signal=0, residual=0;
  for(int i=0;i<80000;i++){
    float sample=int(rng()%2001)-1000;
    float e=echo.cancel(sample*.3f,sample,0);
    if(i>70000){signal+=sample*sample*.09f;residual+=e*e;}
  }
  assert(residual<.01f*signal);
  puts("PASS frame corruption, silence, known delays, speech path and ideal echo");
}
