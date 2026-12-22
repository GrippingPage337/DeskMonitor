#pragma once
#include "desk.h"
namespace qidi {
  void begin(desk::Job& job);
  void refresh();
  bool take(desk::Job& job);
}
