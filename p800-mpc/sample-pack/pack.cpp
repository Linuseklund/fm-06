#include "../../p800-au/Source/P800Engine.h"
#include "../../p800-au/Source/Presets.h"
#include <cstdio>
#include <string>
static void wav24(const std::string& fn,const std::vector<float>&L,const std::vector<float>&R,int sr){FILE*f=fopen(fn.c_str(),"wb");int n=L.size();int data=n*6;
 auto w32=[&](int v){fwrite(&v,4,1,f);};auto w16=[&](short v){fwrite(&v,2,1,f);};
 fwrite("RIFF",1,4,f);w32(36+data);fwrite("WAVEfmt ",1,8,f);w32(16);w16(1);w16(2);w32(sr);w32(sr*6);w16(6);w16(24);fwrite("data",1,4,f);w32(data);
 for(int i=0;i<n;i++)for(float x:{L[i],R[i]}){int q=(int)std::lround(std::max(-1.f,std::min(1.f,x))*8388607);unsigned char b[3]={(unsigned char)(q&255),(unsigned char)((q>>8)&255),(unsigned char)((q>>16)&255)};fwrite(b,1,3,f);}fclose(f);}
int main(){const int sr=44100;
 for(int pi=0;pi<kNumFactory-1;pi++){ // skip "Init"
  p800::Engine e;e.prepare(sr);for(int k=0;k<kNumParams;k++)e.P[kParamIds[k]]=kFactory[pi].v[k];
  std::vector<float>L,R,l(256),r(256);
  const double hold=2.5;e.noteOn(60);
  for(int b=0;b<sr*9/256;b++){if(b==(int)(hold*sr/256))e.noteOff(60);e.render(l.data(),r.data(),256);L.insert(L.end(),l.begin(),l.end());R.insert(R.end(),r.begin(),r.end());}
  float pk=0;for(size_t i=0;i<L.size();i++)pk=std::max(pk,std::max(std::fabs(L[i]),std::fabs(R[i])));
  float g=pk>0?0.891f/pk:1; // -1 dBFS
  size_t end=L.size();while(end>(size_t)(hold*sr)&&std::fabs(L[end-1])*g<0.001f&&std::fabs(R[end-1])*g<0.001f)end--;
  end=std::min(L.size(),end+sr/20);L.resize(end);R.resize(end);
  size_t fade=std::min<size_t>(end,sr/20);for(size_t i=0;i<end;i++){float m=g;if(i>=end-fade)m*= (float)(end-i)/fade;L[i]*=m;R[i]*=m;}
  char fn[128];snprintf(fn,128,"out/P800 %02d %s C3.wav",(pi/8+1)*10+pi%8+1,kFactory[pi].name);
  wav24(fn,L,R,sr);printf("%s %.2fs\n",fn,(double)end/sr);}
}
