
#include <Servo.h>

Servo myServo;
const int servoPin = 9;

const int STOP = 1490;
const int WIND = 1000;
const int UNWIND = 2000;
const unsigned long forwardTime = 700;
const unsigned long reverseTime = 500;
const unsigned long pauseTime = 200;
long restTime = -1;
bool tdConnected = false;
bool emergencyStop = false;

long lastReportedCommand = -999;

unsigned long lastCommand = 0;
unsigned long stateStart = 0;

const unsigned long timeout = 500;

enum State {
  IDLE,
  FORWARD,
  PAUSE,
  REVERSE,
  REST
};

State state = IDLE;

String input = "";
void setup() {

  Serial.begin(115200);
  myServo.attach(servoPin);
  myServo.writeMicroseconds(STOP);
  Serial.println("SYSTEM READY");
}

void loop() {

  unsigned long now = millis();

  while (Serial.available() > 0) {

    char c = Serial.read();

    if (c == '\n') {

      input.trim();


      if (input == "STOP") {

        emergencyStop = true;
        restTime = -1;
        state = IDLE;

        myServo.writeMicroseconds(STOP);

        Serial.println("EMERGENCY STOP");
      }


      else if (input == "RESET") {

        emergencyStop = false;
        restTime = -1;
        state = IDLE;

        tdConnected = false;
        lastReportedCommand = -999;

        myServo.writeMicroseconds(STOP);

        Serial.println("SYSTEM RESET");
      }


      else if (
        !emergencyStop &&
        (
          input == "-1" ||
          input == "4000" ||
          input == "2500" ||
          input == "1500" ||
          input == "800" ||
          input == "300"
        )
      ) {

        restTime = input.toInt();
        lastCommand = now;

        if (!tdConnected) {

          Serial.println("TD CONNECTED");
          tdConnected = true;
        }

        if (restTime != lastReportedCommand) {

          Serial.print("TD RECEIVED: ");
          Serial.println(restTime);

          lastReportedCommand = restTime;
        }
      }

      input = "";

    } else if (input.length() < 16) {

      input += c;
    }
  }


  if (emergencyStop) {

    myServo.writeMicroseconds(STOP);
    return;
  }


  if (now - lastCommand > timeout) {

    restTime = -1;

    myServo.writeMicroseconds(STOP);

    if (tdConnected) {

      Serial.println("TD DISCONNECTED");

      tdConnected = false;
      lastReportedCommand = -999;

      if (state == FORWARD ||
          state == PAUSE ||
          state == REVERSE) {

        emergencyStop = true;
        Serial.println("RESET REQUIRED");
      }
    }

    state = IDLE;
    return;
  }


  switch (state) {

    case IDLE:

      myServo.writeMicroseconds(STOP);

      if (restTime >= 0) {

        myServo.writeMicroseconds(WIND);
        stateStart = now;
        state = FORWARD;
        Serial.println("CLOSING");
      }
      break;

    case FORWARD:

      if (now - stateStart >= forwardTime) {

        myServo.writeMicroseconds(STOP);
        stateStart = now;
        state = PAUSE;
        Serial.println("PAUSE");
      }

      break;

    case PAUSE:

      if (now - stateStart >= pauseTime) {

        myServo.writeMicroseconds(UNWIND);

        stateStart = now;
        state = REVERSE;
        Serial.println("OPENING");
      }

      break;

    case REVERSE:

      if (now - stateStart >= reverseTime) {

        myServo.writeMicroseconds(STOP);
        stateStart = now;
        state = REST;
        Serial.println("RESTING");
      }

      break;

    case REST:

      if (restTime < 0) {

        state = IDLE;
        Serial.println("IDLE");
      }

      else if (
        now - stateStart >=
        (unsigned long)restTime
      ) {

        myServo.writeMicroseconds(WIND);

        stateStart = now;
        state = FORWARD;

        Serial.println("CLOSING");
      }

      break;
  }
}
