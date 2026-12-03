/*
  Test sketch: 4 traffic-light modules + 4 IR sensors
  - Cycles R -> Y -> G for each direction, one at a time
  - Prints IR sensor state to Serial Monitor (115200)
  If lights are ON when they should be OFF (module is common-VCC), set ACTIVE_HIGH = false.
*/

const bool ACTIVE_HIGH = true;
const int ON_LEVEL  = ACTIVE_HIGH ? HIGH : LOW;
const int OFF_LEVEL = ACTIVE_HIGH ? LOW : HIGH;

// {R, Y, G, IR}
int pins[4][4] = {
  {32, 33, 25, 34},  // North (left side of board)
  {23, 22, 21, 19},  // East  (right side)
  {17, 16, 4,  18},  // South (right side)
  {26, 27, 14, 35}   // West  (left side)
};
const char* names[4] = {"North", "East", "South", "West"};

void allOff() {
  for (int d = 0; d < 4; d++)
    for (int c = 0; c < 3; c++) digitalWrite(pins[d][c], OFF_LEVEL);
}

void setup() {
  Serial.begin(115200);
  for (int d = 0; d < 4; d++) {
    for (int c = 0; c < 3; c++) pinMode(pins[d][c], OUTPUT);
    pinMode(pins[d][3], INPUT);
  }
  allOff();
}

void loop() {
  const char* colors[3] = {"RED", "YELLOW", "GREEN"};
  for (int d = 0; d < 4; d++) {
    for (int c = 0; c < 3; c++) {
      allOff();
      digitalWrite(pins[d][c], ON_LEVEL);
      Serial.printf("%s -> %s | IR: N=%d E=%d S=%d W=%d (0 = car detected)\n",
                    names[d], colors[c],
                    digitalRead(pins[0][3]), digitalRead(pins[1][3]),
                    digitalRead(pins[2][3]), digitalRead(pins[3][3]));
      delay(800);
    }
  }
}
