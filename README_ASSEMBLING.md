
ST7735          ESP32-S3
VCC / VDD	    3.3V
GND	            GND	
SCL / SCK	    GPIO 12	
SDA / MOSI	    GPIO 11	
RES / RST	    GPIO 4	
DC / A0	        GPIO 5	
CS	            GPIO 10	
BLK / LED	    3.3V or GPIO 14



# User_Setup.h TFT_eSPI

#define ST7735_DRIVER


#define TFT_WIDTH  128
#define TFT_HEIGHT 160 


#define ST7735_GREENTAB

#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_CS   10
#define TFT_DC    5
#define TFT_RST   4
// #define TFT_BL   14  

#define USE_HSPI_PORT

define SPI_FREQUENCY  27000000
#define SPI_READ_FREQUENCY  20000000

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define SMOOTH_FONT


## Burning usb stick with Arduino IDE
1. Get a T-dongle S3 (ESP32S3) stick (more details at [https://github.com/Xinyuan-LilyGO/T-Dongle-S3/blob/main/docs/en/t-dongle-s3/REAMDE.MD])
2. Open firmware/firmware.ino in Arduino IDE 
3. Install dependencies more details at [https://github.com/Xinyuan-LilyGO/T-Dongle-S3/blob/main/docs/en/t-dongle-s3/REAMDE.MD#arduino-ide-quick-start]
    a. TFT_eSPI at version 2.4.78 https://github.com/Bodmer/TFT_eSPI
    b. OneButton at version 2.0.2 https://github.com/mathertel/OneButton
    c. FastLED at version 3.5.0 https://github.com/FastLED/FastLED
3. Adjust Arduino IDE as per image below ![Arduino burner config](firmware-burner-arduino-config.png "Arduino config")
4. Insert stick while holding the button pressed
5. Upload firmware.ino to the stick
6. Unplug the stick and plug it again (without holding button) again to start using device normally
