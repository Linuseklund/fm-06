#include "../Source/P800Engine.h"
#include "../Source/Presets.h"
#include <cstdio>
int main(){const int sr=48000;for(int pi:{0,1,8}){p800::Engine e;e.prepare(sr);for(int k=0;k<kNumParams;k++)e.P[kParamIds[k]]=kFactory[pi].v[k];
 char fn[64];snprintf(fn,64,"/tmp/cpp_%d.raw",pi);FILE*f=fopen(fn,"wb");std::vector<float>l(256),r(256);
 for(int b=0;b<(int)(2.6*sr/256);b++){if(b==0)for(int n:{60,64,67})e.noteOn(n);if(b==(int)(1.4*sr/256))for(int n:{60,64,67})e.noteOff(n);e.render(l.data(),r.data(),256);fwrite(l.data(),4,256,f);}fclose(f);}}
