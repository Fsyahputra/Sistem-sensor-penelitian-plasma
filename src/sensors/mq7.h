#ifndef MQ7_H
#define MQ7_H
#include "baseGasSensor.h"

class MQ7 : public BaseGasSensor
{
public:
  MQ7(int pin) : BaseGasSensor(pin, "MQ-7")
  {
  }
  void init() override;
  boolean calibrate() override;
};

#endif // MQ7_H