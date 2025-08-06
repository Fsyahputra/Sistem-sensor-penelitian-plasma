#include "mq135.h"

void MQ135::init()
{
  mqSensor->init();
  mqSensor->serialDebug(true);
  mqSensor->setA(mq135RegressionA);
  mqSensor->setB(mq135RegressionB);
  mqSensor->setR0(ratioMq135cleanAir);
  mqSensor->setRL(10.0); // Default RL value
}

boolean MQ135::calibrate()
{
  Serial.println("Calibrating MQ-135 sensor...");
  float sumR0 = 0.0;
  for (int i = 0; i < 20; i++)
  {
    mqSensor->update();
    sumR0 += mqSensor->calibrate(ratioMq135cleanAir, mq135CalibrationFactor);
    Serial.print("Calibration iteration: ");
    Serial.println(i + 1);
    vTaskDelay(1000 / portTICK_PERIOD_MS); // Wait for 1 second between iterations
  }
  float averageR0 = sumR0 / 20.0;
  mqSensor->setR0(averageR0);
  Serial.print("Average R0 after calibration: ");
  Serial.println(averageR0);
  return true;
}