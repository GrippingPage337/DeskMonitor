#pragma once
#include <stdint.h>
#include <stddef.h>
namespace phone {
// One repeat byte and three RGB bytes per run. Worst case 4 bytes/pixel.
inline size_t packLine(const uint8_t* rgb, size_t pixels, uint8_t* out) {
  size_t n=0;
  while (pixels) {
    size_t count=1;
    while (count<255 && count<pixels && rgb[3*count]==rgb[0] &&
           rgb[3*count+1]==rgb[1] && rgb[3*count+2]==rgb[2]) ++count;
    out[n++]=count;
    for (int i=0;i<3;i++) out[n++]=rgb[i];
    pixels-=count;
    rgb+=count*3;
  }
  return n;
}
}
