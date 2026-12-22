// Small, bounded messages for the original Kasa IoT light service.
// Reference for interoperability: python-kasa, iotbulb and xortransport.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace kl135 {
constexpr char statusRequest[]=R"({"system":{"get_sysinfo":{}}})";
constexpr char service[]="smartlife.iot.smartbulb.lightingservice";
constexpr char transition[]="transition_light_state";
constexpr size_t MAX_REPLY=4096;

inline bool makeRequest(char* dst,size_t size,int power,int level) {
  if ((power!=0 && power!=1) || (level!=-1 && (!power || level<1 || level>100))) return false;
  char extra[24]="";
  if (level>=1) snprintf(extra,sizeof(extra),",\"brightness\":%d",level);
  int n=snprintf(dst,size,
      "{\"%s\":{\"%s\":{\"on_off\":%d,\"ignore_default\":%d,\"transition_period\":0%s}}}",
      service,transition,power,level!=-1,extra);
  return n>0 && size_t(n)<size;
}

// TP-Link's documented community wire format. One length-prefixed message per request.
inline size_t frame(const char* json,uint8_t* packet,size_t size) {
  size_t n=strlen(json);
  if (!n || n+4>size || n>MAX_REPLY) return 0;
  packet[0]=packet[1]=0;
  packet[2]=uint8_t(n>>8); packet[3]=uint8_t(n);
  uint8_t previous=171;
  for (size_t i=0;i<n;i++) packet[4+i]=(previous^=uint8_t(json[i]));
  return n+4;
}
inline size_t payloadSize(const uint8_t* header) {
  if (header[0] || header[1]) return 0;
  size_t n=256u*header[2]+header[3];
  return n<=MAX_REPLY ? n : 0;
}
inline void unpack(uint8_t* body,size_t size) {
  uint8_t previous=171;
  for (size_t i=0;i<size;i++) {
    uint8_t next=body[i];
    body[i]^=previous;
    previous=next;
  }
}
inline int hexDigit(char c) {
  if (c>='0' && c<='9') return c-'0';
  if (c>='a' && c<='f') return c-'a'+10;
  if (c>='A' && c<='F') return c-'A'+10;
  return -1;
}
inline bool parseMac(const char* s,uint8_t* bytes) {
  if (!s) return false;
  for (int i=0;i<6;i++) {
    if (i && (*s==':' || *s=='-')) ++s;
    if (!s[0] || !s[1]) return false;
    int a=hexDigit(*s++), b=hexDigit(*s++);
    if (a<0 || b<0) return false;
    bytes[i]=uint8_t(16*a+b);
  }
  return !*s;
}
inline bool correctBulb(const char* model,const char* actual,const char* expected) {
  if (!model || strncmp(model,"KL135",5) || (model[5] && model[5]!='(')) return false;
  if (!expected || !*expected) return true;
  uint8_t a[6],b[6];
  return parseMac(actual,a) && parseMac(expected,b) && !memcmp(a,b,sizeof(a));
}
}  // namespace kl135
