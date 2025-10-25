#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <RoboEyesManager.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_MPU6050 mpu;
RoboEyesManager roboEyesManager(display);

#define I2C_SDA_PIN 8
#define I2C_SCL_PIN 9

#define BUTTON_PIN 7
#define MIC_PIN 4

bool buttonPressed = false;
int micValue = 0;
float accelX = 0, accelY = 0, accelZ = 0;
float gyroX = 0, gyroY = 0, gyroZ = 0;
float temperature = 0;
bool mpuConnected = false;

bool isLifted = false;
bool isShaken = false;
bool isTilted = false;
unsigned long lastShakeTime = 0;
const unsigned long shakeCooldown = 500;

void scanI2C()
{
  byte error, address;
  int nDevices = 0;

  Serial.println("Scanning for I2C devices...");

  for (address = 1; address < 127; address++)
  {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();

    if (error == 0)
    {
      Serial.print("I2C device found at 0x");
      if (address < 16)
        Serial.print("0");
      Serial.print(address, HEX);

      if (address == 0x3C || address == 0x3D)
      {
        Serial.print(" (SSD1306 OLED)");
      }
      else if (address == 0x68 || address == 0x69)
      {
        Serial.print(" (MPU6050)");
      }
      Serial.println();
      nDevices++;
    }
  }

  if (nDevices == 0)
  {
    Serial.println("No I2C devices found\n");
  }
  else
  {
    Serial.print("Found ");
    Serial.print(nDevices);
    Serial.println(" I2C device(s)\n");
  }
}

void detectMotion()
{
  float accelMagnitude = sqrt(accelX * accelX + accelY * accelY + accelZ * accelZ);

  if (!isLifted && accelMagnitude < 7.0)
  {
    isLifted = true;
    roboEyesManager.isLifted();
  }
  else if (isLifted && accelMagnitude > 9.5)
  {
    isLifted = false;
    roboEyesManager.isPutDown();
  }

  float gyroMagnitude = sqrt(gyroX * gyroX + gyroY * gyroY + gyroZ * gyroZ);

  if (gyroMagnitude > 3.0 && millis() - lastShakeTime > shakeCooldown)
  {
    isShaken = true;
    lastShakeTime = millis();
    roboEyesManager.isShaken();
  }

  if (abs(accelX) > 4.0)
  {
    if (!isTilted)
    {
      isTilted = true;

      if (accelX < -4.0)
      {
        roboEyesManager.isTiltedLeft();
      }
      else if (accelX > 4.0)
      {
        roboEyesManager.isTiltedRight();
      }
    }
  }
  else
  {
    isTilted = false;
  }
}

void setup()
{
  Serial.begin(115200);
  Serial.println("\n\n=== System Starting ===");

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);

  Serial.println("I2C initialized on SDA=8, SCL=9");

  Serial.println("Scanning I2C bus...");
  scanI2C();

  Serial.println("\nInitializing OLED...");
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
  {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;
  }

  Serial.println("OLED initialized successfully");

  pinMode(BUTTON_PIN, INPUT);
  Serial.println("Button initialized on pin 7");

  pinMode(MIC_PIN, INPUT);
  Serial.println("Microphone initialized on pin 4");

  Serial.println("\nInitializing MPU6050...");

  if (mpu.begin(0x68, &Wire))
  {
    Serial.println("✓ MPU6050 initialized successfully!");
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    mpuConnected = true;
  }
  else
  {
    Serial.println("✗ MPU6050 not found - continuing without it");
    mpuConnected = false;
  }

  Serial.println("\n=== System Ready ===\n");
  roboEyesManager.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 100);
}

void loop()
{

  buttonPressed = digitalRead(BUTTON_PIN);

  micValue = analogRead(MIC_PIN);

  if (mpuConnected)
  {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    accelX = a.acceleration.x;
    accelY = a.acceleration.y;
    accelZ = a.acceleration.z;
    gyroX = g.gyro.x;
    gyroY = g.gyro.y;
    gyroZ = g.gyro.z;
    temperature = temp.temperature;

    detectMotion();
  }

  roboEyesManager.update();

  if (buttonPressed)
  {
    roboEyesManager.isButtonPressed();
  }

  if (micValue > 2900)
  {
    roboEyesManager.isMicTriggered();
  }
}
