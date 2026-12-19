// Backward-compatibility lock for the ORIGINAL preset generator (Source/Presets.h).
// Hashes gen()/nameOf() for 198 categories x 4096 sampled indices (incl. 0, 499999, boundaries).
// Usage: preset_golden            -> prints manifest
//        preset_golden --check F  -> compares against saved manifest F, exit 1 on any change
#include "../Source/Presets.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace fp;
static uint64_t H(uint64_t h, const void* p, size_t n){ auto b=(const unsigned char*)p; for(size_t i=0;i<n;i++){h^=b[i];h*=1099511628211ULL;} return h; }
int main(int argc,char**argv){
  std::string out; char buf[128];
  for(int c=0;c<numCats();c++){
    uint64_t h=1469598103934665603ULL;
    for(int s=0;s<4096;s++){
      int64_t k = s<2048 ? s : (s<4094 ? (int64_t)s*121 : (s==4094? 0 : PER-1)); if(k>=PER) k=PER-1;
      int64_t id=idOf(c,k); Preset p=gen(id); std::string nm=nameOf(id);
      h=H(h,&id,8); h=H(h,&p,sizeof(p)); h=H(h,nm.data(),nm.size());
    }
    snprintf(buf,sizeof buf,"%d\t%s\t%016llx\n",c,catName(c),(unsigned long long)h); out+=buf;
  }
  if(argc>2&&!strcmp(argv[1],"--check")){
    FILE*f=fopen(argv[2],"rb"); if(!f){puts("no manifest");return 2;}
    std::string g; char b[256]; while(size_t n=fread(b,1,sizeof b,f)) g.append(b,n); fclose(f);
    if(g==out){printf("OK: all %d categories identical to golden manifest\n",numCats());return 0;}
    puts("MISMATCH: original preset generation changed"); return 1; }
  fputs(out.c_str(),stdout); return 0; }
