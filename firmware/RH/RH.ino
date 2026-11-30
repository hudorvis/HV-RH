#include <HVRH.h>
const char imageTag[]="HVRH_ROLE=RH;BOARD=EDGEBOX-ESP100;";
hvrh::Node node(hvrh::Role::Rh);
void setup(){node.setImageTag(imageTag);node.begin();}
void loop(){node.tick();delay(1);}
