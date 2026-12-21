// Helpers shared by the host-side tests and previews.
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include "model.h"
#include "timeutil.h"

inline std::string readFile(const char* path) {
  FILE* f = fopen(path, "rb");
  if (!f) {
    fprintf(stderr, "can't open %s\n", path);
    exit(1);
  }
  std::string s;
  char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) s.append(buf, n);
  fclose(f);
  return s;
}

inline AppData loadFixture(const char* path) {
  std::string json = readFile(path);
  AppData d;
  char err[64];
  if (!parsePayload(json.c_str(), json.size(), d, err, sizeof(err))) {
    fprintf(stderr, "fixture rejected: %s\n", err);
    exit(1);
  }
  return d;
}

inline LocalTime at(int y, int mo, int d, int h, int mi) {
  struct tm t = {};
  t.tm_year = y - 1900;
  t.tm_mon = mo - 1;
  t.tm_mday = d;
  t.tm_hour = h;
  t.tm_min = mi;
  return localFromTm(t);
}
