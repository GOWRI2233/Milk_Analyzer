#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_TCS34725.h>

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- SENSOR PINS ----------------
#define PH_PIN 34
#define TDS_PIN 35
#define GAS_PIN 32

// ---------------- COLOR SENSOR ----------------
Adafruit_TCS34725 tcs(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X
);

bool colorSensorOK = false;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // I2C using GPIO 26 (SDA) & GPIO 27 (SCL)
  Wire.begin(26, 27);

  // LCD INIT
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Milk Analyzer");
  lcd.setCursor(0, 1);
  lcd.print("System Start");
  delay(2000);
  lcd.clear();

  // COLOR SENSOR INIT
  if (!tcs.begin()) {
    Serial.println("TCS34725 NOT FOUND");
    lcd.setCursor(0, 0);
    lcd.print("Color Error");
    colorSensorOK = false;  // Sensor not found
  } else {
    Serial.println("TCS34725 FOUND");
    colorSensorOK = true;
  }
}

void loop() {
  // ---------------- READ RAW VALUES ----------------
  int phRaw = analogRead(PH_PIN);
  int tdsRaw = analogRead(TDS_PIN);
  int gasRaw = analogRead(GAS_PIN);

  // ---------------- CONVERT VALUES ----------------
  float ph = (phRaw / 4095.0) * 14.0;
  float tds = (tdsRaw / 4095.0) * 2000.0;

  // ---------------- READ COLOR ----------------
  uint16_t r = 0, g = 0, b = 0, c = 0;
  String color = "Unknown";
  if (colorSensorOK) {
    tcs.getRawData(&r, &g, &b, &c);

    // ---------------- COLOR ANALYSIS ----------------
    if (r > g && r > b) color = "Yellow";
    else color = "White";
  }

  // ---------------- FRESHNESS ----------------
  String freshness;
  if (gasRaw > 2300 || ph < 6.3)
    freshness = "Spoiled";
  else if (gasRaw > 1800)
    freshness = "Slight";
  else
    freshness = "Fresh";

  // ---------------- MILK TYPE ----------------
  String milkType;
  if (ph >= 6.5 && ph <= 6.8 && tds >= 500 && tds <= 900)
    milkType = "Cow";
  else if (ph >= 6.7 && ph <= 7.1 && tds >= 900 && tds <= 1500)
    milkType = "Buffalo";
  else
    milkType = "Unknown";

  if (freshness == "Spoiled")
    milkType = "Spoiled Milk";

  // ---------------- PRODUCT ----------------
  String product;
  if (freshness == "Fresh") {
    if (milkType == "Cow") product = "Curd / Tea";
    else if (milkType == "Buffalo") product = "Ghee / Paneer";
    else product = "Use Fresh";
  } else if (milkType == "Spoiled Milk") {  
    product = "Plant fertilizer/compost";
  }

  // ---------------- SERIAL MONITOR ----------------
  Serial.println("------ Milk Analyzer ------");
  Serial.print("pH: "); Serial.println(ph);
  Serial.print("TDS: "); Serial.println(tds);
  Serial.print("Gas: "); Serial.println(gasRaw);
  if (colorSensorOK) {
    Serial.print("R G B C: ");
    Serial.print(r); Serial.print(" ");
    Serial.print(g); Serial.print(" ");
    Serial.print(b); Serial.print(" ");
    Serial.println(c);
    Serial.print("Color: "); Serial.println(color);
  } else {
    Serial.println("Color Sensor Not Detected");
  }
  Serial.print("Milk Type: "); Serial.println(milkType);
  Serial.print("Freshness: "); Serial.println(freshness);
  Serial.print("Product: "); Serial.println(product);
  Serial.println("---------------------------\n");

  // ---------------- LCD SCREEN ----------------
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Milk:");
  lcd.print(milkType);

  lcd.setCursor(0, 1);
  lcd.print("Fresh:");
  lcd.print(freshness);
  delay(2500);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Color:");
  lcd.print(color);

  lcd.setCursor(0, 1);
  lcd.print("Prod:");
  lcd.print(product);
  delay(2500);
}
