#include "art.h"
#include "model.h"
#include <cassert>
#include <cstring>
int main(){
 for(int y=0;y<art::SUBURBAN_H;y++)assert(strlen(art::SUBURBAN[y])==art::SUBURBAN_W);
 AppData d{};d.valid=true;d.nShifts=7;
 for(int i=0;i<7;i++){d.shifts[i].day=i;d.shifts[i].off=true;}
 assert(weekReady(d,0));d.nShifts=6;assert(!weekReady(d,0));d.nShifts=7;
 d.shifts[0].off=false;assert(!weekReady(d,0));d.shifts[0].s=1080;d.shifts[0].e=1530;
 assert(weekReady(d,0));d.shifts[1].day=2;assert(!weekReady(d,0));
}
