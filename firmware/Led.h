#ifndef Led_h
#define Led_h
#include <Arduino.h>
class LedClass {
  private:
    LedClass() = default;

  public:
    LedClass(const LedClass&) = delete;
    LedClass& operator=(const LedClass&) = delete;

    static    LedClass& getInstance();
    void      init();
    void      tick();
    void      setBlinking();
    void      setModeDefault();
    void      setOn();
    void      setOff();
    void      setModePrev();
    void      setRed();
    void      setBlue();
    void      setCyan();
};

// Expose a clean global alias
extern LedClass& LED;
#endif
