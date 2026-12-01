// HV RH v26.12.01.05 — display-independent RS485 framework; GUI deferred.
#include "HmiLink.h"
hvrh::HmiLink hmiLink(false);
void setup() { Serial.begin(115200); hmiLink.begin(); }
void loop() { hmiLink.tick(); delay(1); }
