#include "wiiIRcam.h"
#include <MouseBLE.h>
#include <KeyboardBLE.h>
#include "hardware/clocks.h"

// IR座標からマウス座標に変換するときのオフセット
#define WIIMOTE_MOUSE_OFFSET 120

#define LEFT_MOUSE_PIN    22
#define RIGHT_MOUSE_PIN   20

#define BATTERY_PIN       28

#define POLLING_RATE 20

#define CLOCK_PIN 21

wiiIRcam cam;

// マウス座標 (IR座標ではない)
volatile int32_t formerX  = 0, formerY = 0, currentX, currentY, outX, outY;

volatile uint8_t sensitivity = 2;

// LPF用定数
const float T = POLLING_RATE;
const float Ti = 100;

void blinkLed(uint8_t times){
  for(times++; times > 0; times--){
    digitalWrite(LED_BUILTIN, HIGH);
    delay(80);
    digitalWrite(LED_BUILTIN, LOW);
    delay(80);
  }
}

void setup() {
  clock_gpio_init(CLOCK_PIN, CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_CLK_SYS, 8.0f);

  MouseBLE.setAbsolute(true);
  MouseBLE.begin("IRMouse");
  KeyboardBLE.begin();

  pinMode(LEFT_MOUSE_PIN, INPUT_PULLUP);
  pinMode(RIGHT_MOUSE_PIN, INPUT_PULLUP);

  pinMode(BATTERY_PIN, INPUT);

  //pinMode(ADJUST_PIN, INPUT_PULLUP);

  pinMode(LED_BUILTIN, OUTPUT);

  Serial.begin(115200);
  cam.begin();
}


void loop(){
  for(uint8_t i=0; i<100; i++){
    // カーソル
    if( cam.get() ){
      char str[128];
      sprintf(str, "%d,%d,%d,%d,%d,%d,%d,%d\n", cam.x1, cam.y1, cam.x2, cam.y2, cam.x3, cam.y3, cam.x4, cam.y4);
      Serial.print(str);

      if(cam.x1 != 1023 && cam.y1 != 1023 ){
        currentX = map(1023-cam.x1, WIIMOTE_X_MIN + WIIMOTE_MOUSE_OFFSET, WIIMOTE_X_MAX - WIIMOTE_MOUSE_OFFSET, 0, INT16_MAX);
        currentY = map(cam.y1, WIIMOTE_Y_MIN + WIIMOTE_MOUSE_OFFSET, WIIMOTE_Y_MAX - WIIMOTE_MOUSE_OFFSET, 0, INT16_MAX);

        outX = Ti/(T+Ti)*formerX + T/(T+Ti)*currentX;
        outY = Ti/(T+Ti)*formerY + T/(T+Ti)*currentY;

        if(INT16_MAX < outX){
          outX = INT16_MAX;
        } else if(outX < INT16_MIN){
          outX = INT16_MIN;
        }

        if(INT16_MAX < outY){
          outY = INT16_MAX;
        } else if(outY <= 0){
          outY = INT16_MIN + 1;
        }

        MouseBLE.move( outX, outY );
      }

      formerX = outX;
      formerY = outY;
    }

    // ボタン
    if( !digitalRead(LEFT_MOUSE_PIN) ){
      //MouseBLE.press(MOUSE_LEFT);
      KeyboardBLE.press(KEY_RIGHT_ARROW);
    } else if( digitalRead(LEFT_MOUSE_PIN) ){
      //MouseBLE.release(MOUSE_LEFT);
      KeyboardBLE.release(KEY_RIGHT_ARROW);
    }

    if( !digitalRead(RIGHT_MOUSE_PIN) ){
      //MouseBLE.press(MOUSE_RIGHT);
      KeyboardBLE.press(KEY_LEFT_ARROW);
    } else if( digitalRead(RIGHT_MOUSE_PIN) ){
      //MouseBLE.release(MOUSE_RIGHT);
      KeyboardBLE.release(KEY_LEFT_ARROW);
    }


    if( BOOTSEL ){
      while(BOOTSEL){
        delay(1);
      }
      
      (4 <= sensitivity) ? (sensitivity = 0) : (sensitivity++);

      blinkLed(sensitivity);
      
      cam.begin(sensitivity);
    }

    delay(POLLING_RATE);
  }


  // ここは実測値で調節した
  float voltage = 2*analogRead(BATTERY_PIN)* 3.3 / 1024.0;
  int parcentage = int(100*(voltage-2.7));
  if(parcentage > 100) parcentage = 100;
  if(parcentage < 0) parcentage = 0;
  MouseBLE.setBattery(parcentage); //0-100
}
