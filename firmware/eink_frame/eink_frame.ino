// eink_frame — upload ONCE. After that, change the picture from
// update.html (in this folder) over USB-C. No re-uploading.
//
// Protocol (115200 baud, USB CDC):
//   host "?\n"   -> "READY"
//   host "IMG\n" + 5000 bytes black plane + 5000 bytes red plane
//                -> "GOT", then "DONE" when the screen has refreshed
// Planes: 200x200, 1 bit/pixel, MSB first, 25 bytes per row, 1 = ink.

#include <GxEPD2_3C.h>

#define CS   D1
#define DC   D3
#define RST  D2
#define BUSY D4

GxEPD2_3C<GxEPD2_154_Z90c, GxEPD2_154_Z90c::HEIGHT> display(GxEPD2_154_Z90c(CS, DC, RST, BUSY));

const int PLANE = 5000;
uint8_t blackPlane[PLANE];
uint8_t redPlane[PLANE];
String line;

void drawPlanes() {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.drawBitmap(0, 0, blackPlane, 200, 200, GxEPD_BLACK);
    display.drawBitmap(0, 0, redPlane, 200, 200, GxEPD_RED);
  } while (display.nextPage());
  display.hibernate();
}

void handle(const String& cmd) {
  if (cmd == "?") {
    Serial.println("READY");
  } else if (cmd == "IMG") {
    if (Serial.readBytes(blackPlane, PLANE) != PLANE ||
        Serial.readBytes(redPlane, PLANE) != PLANE) {
      Serial.println("ERR timeout");
      return;
    }
    Serial.println("GOT");
    unsigned long t0 = millis();
    drawPlanes();
    Serial.print("TIME ");
    Serial.println(millis() - t0);           // real refresh ~15000 ms
    Serial.println("DONE");
  }
}

void setup() {
  Serial.setRxBufferSize(12000);
  Serial.begin(115200);
  Serial.setTimeout(4000);
  SPI.begin(D8, D9, D10, CS);              // SCK, MISO, MOSI, CS
  display.init(0, true, 10, false);        // 0 = no debug prints on Serial
  display.setRotation(0);
  Serial.println("READY");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { handle(line); line = ""; }
    else if (c != '\r' && line.length() < 16) line += c;
  }
}
