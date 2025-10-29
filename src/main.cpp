#include <Arduino.h>
/***************************************************************************
* Example sketch for the ADS1220_WE library
*
* This sketch shows how to use two ADS1220 modules attached to the two 
* separate SPI interfaces. This sketch was tested on an ESP32 Dev Board.
* 
***************************************************************************/

#include <ADS1220_WE.h>
#include <SPI.h>
#include <Rtd_Math.h>
// Pin definitions
#define ADS1220_1_CS_PIN    5   // Chip Select
#define ADS1220_1_DRDY_PIN  6   // Data Ready

static long OffsetCalibrateData = 0;
static unsigned char OffsetCalibrateCount = 0;
static long OffsetCalibrateValue = 0;

long RawVoltage;
long CalVoltage;
long GainVoltage;

float FlashGainCorrection = 0xffffffff;
// Create ADS1220 objects
ADS1220_WE ads1 = ADS1220_WE(&SPI, ADS1220_1_CS_PIN, ADS1220_1_DRDY_PIN);

void ADS1220_Offset_Calibrate_Data (int32_t tempData);
long ADS1220_Get_Conversion_Data_Calibrated (void);

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(ADS1220_1_CS_PIN, OUTPUT);
  digitalWrite(ADS1220_1_CS_PIN, HIGH);
  

  Serial.println("CS of ADS1220 forced to HIGH (inactive).");

  Serial.println("Initializing ADS1220 ...");
  if (ads1.init()) {
    Serial.println("ADS1220 connected and functioning!");
  } else {
    Serial.println("ERROR: ADS1220 not responding.");
    //while (1);
  }
  ads1.reset();
  delay(100);

  ads1.setOperatingMode(ADS1220_NORMAL_MODE);
  ads1.setGain(ADS1220_GAIN_16);
  ads1.setDataRate(ADS1220_DR_LVL_0);
  ads1.setIdac1Routing(ADS1220_IDAC_AIN3_REFN1);
  ads1.setIdac2Routing(ADS1220_IDAC_AIN2);
  ads1.setIdacCurrent(ADS1220_IDAC_250_MU_A);
  ads1.setFIRFilter(ADS1220_50HZ_60HZ);
  ads1.setVRefSource(ADS1220_VREF_REFP0_REFN0);
  ads1.setLowSidePowerSwitch(ADS1220_ALWAYS_OPEN);
  ads1.enableTemperatureSensor(false);
  ads1.enableBurnOutCurrentSources(false);

  ads1.setConversionMode(ADS1220_SINGLE_SHOT);
  ads1.setCompareChannels(ADS1220_MUX_AVDD_P_AVSS_2);
  delay(500);
  int calibrateCount = 0;
  int32_t tempData = 0;
  while (calibrateCount < 8)
  {
    tempData = ads1.getRawData();   // Get the raw data
    Serial.print("RawData:");
    Serial.println(tempData);
    ADS1220_Offset_Calibrate_Data (tempData);        // Send results to calibration function
    calibrateCount++;
  }
  Serial.print("CalibrateValue:");
  Serial.println(OffsetCalibrateValue);
  delay(100);
  ads1.setCompareChannels(ADS1220_MUX_1_0);
  ads1.setConversionMode(ADS1220_CONTINUOUS);
  delay(1000);
}

void loop() { 
  long  temperature;
  float T = 0;
  temperature = ADS1220_Get_Conversion_Data_Calibrated();
  // Serial.print("RawData:");
  // Serial.println(temperature);
  T = (interpolateTemperatureValue (temperature));
  Serial.print("Temperature in Degrees C : ");
  Serial.println(T);
  delay(1000);
}

void ADS1220_Offset_Calibrate_Data (int32_t tempData)
{
    int32_t temp = tempData;

    OffsetCalibrateData += temp;
    OffsetCalibrateCount++;
    OffsetCalibrateValue = OffsetCalibrateData / OffsetCalibrateCount;
}

/*************************************************************************************************************************************************
*  ADS1220_Get_Conversion_Data_Calibrated 2147483647
**************************************************************************************************************************************************/
/*!
* @brief Gets the conversion data from the ADS1220 and subtracts the calibration values to return a calibrated conversion data.
*
* This function gets the Conversion Data from the ADS1220. It will then subtract the Calibration Value previously calculated. This function
* is the standard function used to gather the conversion data during normal operations.
*
* The function requires the system to have performed calibration, otherwise the calibration value will be 0.
*
* @param[out]   *conversionData     Pointer to place the 24 bit Calibrated Conversion Data from the ADS1220
*
* @return  None
*
* @note The ADS1220_Get_Conversion_Data() function is used to return raw conversion data, which is used during calibration logic
*
* @sa ADS1220_Get_Conversion_Data()
**************************************************************************************************************************************************/
long ADS1220_Get_Conversion_Data_Calibrated (void)
{
    long temp_voltage;


    temp_voltage = ads1.getRawData();
    RawVoltage = temp_voltage;

    temp_voltage = temp_voltage - OffsetCalibrateValue;

    // CalVoltage = temp_voltage;

    // // Make sure that there is a value in place for the Gain
    // if (*(unsigned long *)&FlashGainCorrection != 0xffffffff)
    //     temp_voltage = (long) ((float)temp_voltage * FlashGainCorrection);

    // GainVoltage = temp_voltage;
  return temp_voltage;
}

