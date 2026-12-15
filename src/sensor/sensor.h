#ifndef SENSOR_H
#define SENSOR_H

namespace sensorModule {
void begin();
int read();
// media a sensor_samples citiri
int readAverage();
// true daca e o pastila in compartiment: valoarea difera (in sus sau in jos) cu cel putin
// sensor_pillDelta de valoarea compartimentului gol (baseline). Valid doar cu usa inchisa.
bool detected(int value, int baseline);
}

#endif
