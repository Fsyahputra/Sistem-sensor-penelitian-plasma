
#ifndef BASEGASSENSOR_H
#define BASEGASSENSOR_H
#include <Arduino.h>
#include <MQUnifiedsensor.h>

class BaseGasSensor
{
protected:
  String boardType = "ESP32";
  float voltageResolution = 3.3;

  int adcBitResolution = 12;
  int pin;

  String sensorType;
  MQUnifiedsensor *mqSensor;

  float ratioMq7cleanAir = 11.8;
  float ratioMq135cleanAir = 3.6;

  float mq7RegressionA = 605.18;
  float mq7RegressionB = -3.937;
  float mq7CalibrationFactor = 0.0;

  float mq135RegressionA = 102.2;
  float mq135RegressionB = -2.473;
  float mq135CalibrationFactor = 0.0;

public:
  BaseGasSensor(int pin, String sensorType)
  {
    this->pin = pin;
    this->sensorType = sensorType;
    mqSensor = new MQUnifiedsensor(boardType, voltageResolution, adcBitResolution, pin, sensorType);
  }

  virtual void init() = 0;

  virtual boolean calibrate() = 0;

  float readSensor()
  {
    mqSensor->update();
    return mqSensor->readSensor();
  }

  ~BaseGasSensor()
  {
    delete mqSensor;
  }
};

#endif // BASEGASSENSOR_H