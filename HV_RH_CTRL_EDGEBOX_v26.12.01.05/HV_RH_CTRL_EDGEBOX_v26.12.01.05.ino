#include "HVRH.h"
const char imageTag[]="HVRH_ROLE=CTRL;BOARD=EDGEBOX-ESP100;";
hvrh::Node node(hvrh::Role::Ctrl);
void setup(){node.setImageTag(imageTag);node.begin();}
void loop(){node.tick();delay(1);}
