#include "../Source/P800Engine.h"
#include "../Source/Presets.h"
#include <cstdio>
static void wav(const char* fn,const std::vector<float>&L,const std::vector<float>&R,int sr){FILE*f=fopen(fn,"wb");int n=L.size();int data=n*4;
 auto w32=[&](int v){fwrite(&v,4,1,f);};auto w16=[&](short v){fwrite(&v,2,1,f);};
 fwrite("RIFF",1,4,f);w32(36+data);fwrite("WAVEfmt ",1,8,f);w32(16);w16(1);w16(2);w32(sr);w32(sr*4);w16(4);w16(16);fwrite("data",1,4,f);w32(data);
 for(int i=0;i<n;i++){short a=(short)std::max(-32767.f,std::min(32767.f,L[i]*32767)),b=(short)std::max(-32767.f,std::min(32767.f,R[i]*32767));w16(a);w16(b);}fclose(f);}
int main(){const int sr=48000;std::vector<float>L,R;
 for(int pi=0;pi<kNumFactory;pi++){p800::Engine e;e.prepare(sr);for(int k=0;k<kNumParams;k++)e.P[kParamIds[k]]=kFactory[pi].v[k];
  int notes[3]={48,52,55};float peak=0;double rms=0;int cnt=0;bool nan=false;
  const int blk=256;std::vector<float>l(blk),r(blk);
  for(int b=0;b<(int)(2.6*sr/blk);b++){
   if(b==0)for(int n:notes)e.noteOn(n+12);
   if(b==(int)(1.4*sr/blk))for(int n:notes)e.noteOff(n+12);
   if(b==(int)(0.7*sr/blk))e.setPitchBend(0.5);
   e.render(l.data(),r.data(),blk);
   for(int i=0;i<blk;i++){if(!std::isfinite(l[i]))nan=true;peak=std::max(peak,std::fabs(l[i]));rms+=l[i]*l[i];cnt++;L.push_back(l[i]);R.push_back(r[i]);}
  }
  printf("%-12s peak %.3f rms %.4f %s\n",kFactory[pi].name,peak,std::sqrt(rms/cnt),nan?"NaN!":"");
 }
 wav("/tmp/p800au_presets.wav",L,R,sr);
 // timing
 p800::Engine e;e.prepare(sr);for(int k=0;k<kNumParams;k++)e.P[kParamIds[k]]=kFactory[1].v[k];for(int n=48;n<52;n++)e.noteOn(n);
 std::vector<float>l(512),r(512);auto t0=clock();for(int i=0;i<sr*10/512;i++)e.render(l.data(),r.data(),512);printf("10s 4-voice strings render: %.3fs CPU\n",(double)(clock()-t0)/CLOCKS_PER_SEC);
}
