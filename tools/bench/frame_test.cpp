#include "frame.h"
#include <cstdio>
#include <cassert>
int main() {
  uint8_t line[960], packet[1280];
  for(int y=0;y<240;y++) {
    for(int x=0;x<320;x++) {
      line[3*x]=y;
      line[3*x+1]=y%2 ? x%256 : 255;
      line[3*x+2]=17;
    }
    auto n=phone::packLine(line,320,packet);
    assert(n==(y%2 ? 1280 : 8));
    fwrite(packet,1,n,stdout);
  }
}
