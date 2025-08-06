#include <Arduino.h>
#include <DFRobot_OxygenSensor.h>
#include <MQUnifiedsensor.h>
#include "sensors/mq7.h"
#include "sensors/mq135.h"
#include "hardWareConstant.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

MQ7 mq7Sensor(Constant::MQ7_PIN);
MQ135 mq135Sensor(Constant::MQ135_PIN);
DFRobot_OxygenSensor oxygenSensor;

QueueHandle_t mq7CalibrationStatus;
QueueHandle_t mq135CalibrationStatus;
QueueHandle_t fileSystemInitStatus;
QueueHandle_t oxygenSensorInitStatus;

QueueHandle_t mq7SensorDataQueue;
QueueHandle_t mq135SensorDataQueue;
QueueHandle_t oxygenSensorDataQueue;

void oxygenSensorInitTask(void *pvParameters)
{
  boolean status = false;
  status = oxygenSensor.begin();
  xQueueOverwrite(oxygenSensorInitStatus, &status);
  vTaskDelete(NULL);
}

void convertSensorDataToJsonChar(float mq7Value, float mq135Value, float oxygenValue, char *jsonBuffer, size_t bufferSize)
{

  JsonDocument doc;
  doc["mq7"] = mq7Value;
  doc["mq135"] = mq135Value;
  doc["oxygen"] = oxygenValue;
  doc["timestamp"] = millis();

  serializeJson(doc, jsonBuffer, bufferSize);
}

void saveSensorDataToFile(const char *filename, const char *data)
{
  bool checkDir = LittleFS.exists("/data");
  if (!checkDir)
  {
    LittleFS.mkdir("/data");
  }

  File file = LittleFS.open(filename, "w");
  if (!file)
  {
    return;
  }
  file.print(data);
  file.close();
  Serial.println("Data saved to file successfully");
}

void oxygenSensorReadTask(void *pvParameters)
{
  while (true)
  {
    float oxygenValue = oxygenSensor.getOxygenData(20);
    xQueueOverwrite(oxygenSensorDataQueue, &oxygenValue);
  }
}

void mq7CalibrationTask(void *pvParameters)
{
  boolean status = false;
  mq7Sensor.init();
  status = mq7Sensor.calibrate();
  xQueueOverwrite(mq7CalibrationStatus, &status);
  vTaskDelete(NULL);
}

void mq135CalibrationTask(void *pvParameters)
{
  boolean status = false;
  mq135Sensor.init();
  status = mq135Sensor.calibrate();
  xQueueOverwrite(mq135CalibrationStatus, &status);
  vTaskDelete(NULL);
}

void setupFileSystemTask(void *pvParameters)
{
  boolean status = LittleFS.begin();
  xQueueOverwrite(fileSystemInitStatus, &status);
  vTaskDelete(NULL);
}

void mq7SensorReadTask(void *pvParameters)
{
  while (true)
  {
    float mq7Value = mq7Sensor.readSensor();
    xQueueOverwrite(mq7SensorDataQueue, &mq7Value);
  }
}

void mq135SensorReadTask(void *pvParameters)
{
  while (true)
  {
    float mq135Value = mq135Sensor.readSensor();
    xQueueOverwrite(mq135SensorDataQueue, &mq135Value);
  }
}

bool checkIsSameToLastValue(float currentValue, float lastValue)
{
  return fabs(currentValue - lastValue) < 0.01;
}

void processSensorDataTask(void *pvParameters)
{
  char jsonBuffer[256];
  float mq7Value, mq135Value, oxygenValue;
  float mq7LastValue = 0.0;
  float mq135LastValue = 0.0;
  float oxygenLastValue = 0.0;

  while (true)
  {
    if (xQueuePeek(mq7SensorDataQueue, &mq7Value, 0) &&
        xQueuePeek(mq135SensorDataQueue, &mq135Value, 0) &&
        xQueuePeek(oxygenSensorDataQueue, &oxygenValue, 0))
    {
      if (checkIsSameToLastValue(mq7Value, mq7LastValue) &&
          checkIsSameToLastValue(mq135Value, mq135LastValue) &&
          checkIsSameToLastValue(oxygenValue, oxygenLastValue))
      {
        continue; // Skip processing if values are the same
      }

      mq7LastValue = mq7Value;
      mq135LastValue = mq135Value;
      oxygenLastValue = oxygenValue;
      convertSensorDataToJsonChar(mq7Value, mq135Value, oxygenValue, jsonBuffer, sizeof(jsonBuffer));
      saveSensorDataToFile("/data/sensor_data.json", jsonBuffer);
    }
  }
}

void SerialPrintTask(void *pvParameters)
{
  float mq7Value, mq135Value, oxygenValue;
  float mq7LastValue = 0.0;
  float mq135LastValue = 0.0;
  float oxygenLastValue = 0.0;
  while (true)
  {
    if (xQueuePeek(mq7SensorDataQueue, &mq7Value, 0) &&
        xQueuePeek(mq135SensorDataQueue, &mq135Value, 0) &&
        xQueuePeek(oxygenSensorDataQueue, &oxygenValue, 0))
    {

      if (checkIsSameToLastValue(mq7Value, mq7LastValue) &&
          checkIsSameToLastValue(mq135Value, mq135LastValue) &&
          checkIsSameToLastValue(oxygenValue, oxygenLastValue))
      {
        continue; // Skip printing if values are the same
      }
      mq7LastValue = mq7Value;
      mq135LastValue = mq135Value;
      oxygenLastValue = oxygenValue;

      Serial.print("MQ7: ");
      Serial.print(mq7Value);
      Serial.print(" | MQ135: ");
      Serial.print(mq135Value);
      Serial.print(" | Oxygen: ");
      Serial.println(oxygenValue);
    }
    delay(1000); // Adjust the delay as needed
  }
}

void initQueue()
{
  mq7CalibrationStatus = xQueueCreate(1, sizeof(boolean));
  mq135CalibrationStatus = xQueueCreate(1, sizeof(boolean));
  fileSystemInitStatus = xQueueCreate(1, sizeof(boolean));
  if (mq7CalibrationStatus == NULL || mq135CalibrationStatus == NULL || fileSystemInitStatus == NULL)
  {
    Serial.println("Failed to create status queues");
    delay(1000);
    Serial.println("Restarting...");
    delay(1000);
    ESP.restart();
    return;
  }
}

void restartWithMessage(const char *message)
{
  Serial.println(message);
  delay(1000);
  Serial.println("Restarting...");
  delay(1000);
  ESP.restart();
}

void setup()
{
  Serial.begin(Constant::BAUD_RATE);
  Serial.println("Starting Plasma  Sensor System...");
  initQueue();
  bool fileSystemStatus = false;
  bool oxygenSensorStatus = false;
  bool mq7Status = false;
  bool mq135Status = false;

  xTaskCreate(setupFileSystemTask, "Setup File System", 2048, NULL, 0, NULL);
  xTaskCreate(oxygenSensorInitTask, "Oxygen Sensor Init", 2048, NULL, 0, NULL);
  xTaskCreate(mq7CalibrationTask, "MQ7 Calibration", 2048, NULL, 1, NULL);
  xTaskCreate(mq135CalibrationTask, "MQ135 Calibration", 2048, NULL, 1, NULL);

  Serial.println("Waiting for file system initialization...");
  xQueueReceive(fileSystemInitStatus, &fileSystemStatus, portMAX_DELAY);
  if (!fileSystemStatus)
  {
    restartWithMessage("Failed to initialize file system");
    return;
  }
  Serial.println("Waiting for oxygen sensor initialization...");
  xQueueReceive(oxygenSensorInitStatus, &oxygenSensorStatus, portMAX_DELAY);
  if (!oxygenSensorStatus)
  {
    restartWithMessage("Failed to initialize oxygen sensor");
    return;
  }

  Serial.println("Oxygen sensor initialized successfully");
  delay(1000);
  Serial.println("Waiting for MQ7 calibration status...");
  xQueueReceive(mq7CalibrationStatus, &mq7Status, portMAX_DELAY);
  if (!mq7Status)
  {
    restartWithMessage("MQ7 calibration failed");
    return;
  }

  Serial.println("Waiting for MQ135 calibration status...");
  xQueueReceive(mq135CalibrationStatus, &mq135Status, portMAX_DELAY);
  if (!mq135Status)
  {
    restartWithMessage("MQ135 calibration failed");
    return;
  }
  Serial.println("Starting sensor read tasks...");
  delay(1000);

  xTaskCreatePinnedToCore(oxygenSensorReadTask, "Sensor Read Task", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(mq135SensorReadTask, "MQ135 Read Task", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(mq7SensorReadTask, "MQ7 Read Task", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(processSensorDataTask, "Process Sensor Data", 2048, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(SerialPrintTask, "Serial Print Task", 2048, NULL, 1, NULL, 1);

  Serial.println("All tasks started successfully");
}

void loop()
{
  // The main loop is intentionally left empty as all tasks are handled in separate threads.
  // This allows for concurrent execution of sensor readings and processing.
  vTaskDelay(portMAX_DELAY); // Prevents the loop from running continuously
}
