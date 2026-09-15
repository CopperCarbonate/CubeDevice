#include "CubeApp.h"
// Only one application object; module state is owned by CubeApp.
CubeApp app;
void setup() { app.setup(); }
void loop() { app.update(); }
