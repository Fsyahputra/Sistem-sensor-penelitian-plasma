#ifndef MQ135_H
#define MQ135_H
#include "baseGasSensor.h"

class MQ135 : public BaseGasSensor
{
public:
  MQ135(int pin) : BaseGasSensor(pin, "MQ-135")
  {
  }
  void init() override;
  boolean calibrate() override;
  
};

#endif // MQ135_H