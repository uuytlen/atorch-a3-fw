#include "hlw8110_regs.h"
#include <stdint.h>

/**
 * @brief  Library functions result data type
 */
typedef enum HLW8110_Result_e
{
  HLW8110_OK              = 0,
  HLW8110_FAIL            = 1,
  HLW8110_INVALID_PARAM   = 2,
} HLW8110_Result_t;

/**
 * @brief  PGA gain
 */
typedef enum HLW8110_PGA_e
{
  HLW8110_PGA_1   = 0,
  HLW8110_PGA_2   = 1,
  HLW8110_PGA_4   = 2,
  HLW8110_PGA_8   = 3,
  HLW8110_PGA_16  = 4,
  HLW8110_PGA_NONE = 5
} HLW8110_PGA_t;

/**
 * @brief  Data update frequency
 */
typedef enum HLW8110_DataUpdateFreq_e
{
  HLW8110_DATA_UPDATE_FREQ_3_4HZ = 0,
  HLW8110_DATA_UPDATE_FREQ_6_8HZ = 1,
  HLW8110_DATA_UPDATE_FREQ_13_65HZ = 2,
  HLW8110_DATA_UPDATE_FREQ_27_3HZ = 3
} HLW8110_DataUpdateFreq_t;

/**
 * @brief  Enable/Disable type
 */
typedef enum HLW8110_EnDis_e
{
  HLW8110_ENDIS_NOCHANGE = -1,
  HLW8110_ENDIS_DISABLE = 0,
  HLW8110_ENDIS_ENABLE = 1
} HLW8110_EnDis_t;

/**
 * @brief  Function type for Initialize/Deinitialize the platform dependent layer.
 * @retval 
 *         -  0: The operation was successful.
 *         - -1: The operation failed. 
 */
typedef int8_t (*HLW8110_Platform_InitDeinit_t)(void);

/**
 * @brief  Function type for Set/Reset GPIO pin.
 * @param  Level: 0 for reset, 1 for set
 * @retval 
 *         -  0: The operation was successful.
 *         - -1: Failed to set/reset GPIO pin.
 */
typedef int8_t (*HLW8110_Platform_SetLevelGPIO_t)(uint8_t Level);

/**
 * @brief  Function type for delay.
 * @param  Delay: Delay
 * @retval 
 *         -  0: The operation was successful.
 *         - -1: Failed
 */
typedef int8_t (*HLW8110_Platform_Delay_t)(uint8_t Delay);

/**
 * @brief  Function type for Send/Receive data to/from the slave through UART.
 * @param  Data: Pointer to data to send/receive
 * @param  Len: data len in Bytes
 * @retval 
 *         -  0: The operation was successful.
 *         - -1: Failed to send/receive.
 */
typedef int8_t (*HLW8110_Platform_UART_SendReceive_t)(uint8_t *Data,
                                                      uint8_t Len);
/**
 * @brief  Platform dependent layer data type
 * @note   It is optional to initialize this functions:
 *         - Init
 *         - DeInit
 * @note   If using SPI, user must initialize this this functions before using library:
 *         - SendReceive
 *         - SetLevelSCSN
 * @note   If using UART, user must initialize this this functions before using library:
 *         - Send
 *         - Receive
 * @note   If success the functions must return 0 
 */
typedef struct HLW8110_Platform_s
{
  // Initialize platform dependent layer
  HLW8110_Platform_InitDeinit_t Init;
  // De-initialize platform dependent layer
  HLW8110_Platform_InitDeinit_t DeInit;

  // Millisecond delay
  HLW8110_Platform_Delay_t DelayMs;

  // Platform dependent layer for SPI or UART
  union
  {
    struct
    {
      // Send data
      HLW8110_Platform_UART_SendReceive_t Send;
      // Receive data
      HLW8110_Platform_UART_SendReceive_t Receive;
    } UART;
  };
} HLW8110_Platform_t;


/**
 * @brief  Handler data type
 * @note   User must initialize this this functions before using library:
 *         - PlatformInit
 *         - PlatformDeInit
 *         - PlatformSend
 *         - PlatformReceive
 * @note   If success the functions must return 0 
 */
typedef struct HLW8110_Handler_s
{
  // Coefficients
  struct
  {
    uint16_t PowerPAC;
    uint16_t PowerSC;
    uint16_t EnergyAC;
  } CoefReg;

  struct
  {
    float KU;
    float KI;
  } ResCoef;

  struct
  {
    HLW8110_PGA_t U;
    HLW8110_PGA_t A;
  } PGA;

  
  uint16_t HFconst;
  uint32_t CLKI;

  // Platform dependent layer
  HLW8110_Platform_t Platform;
} HLW8110_Handler_t;


/* Exported Macros --------------------------------------------------------------*/
/**
 * @brief  Link platform dependent layer functions to handler
 * @param  HANDLER: Pointer to handler
 * @param  FUNC: Function name
 */
#define HLW8110_PLATFORM_LINK_INIT(HANDLER, FUNC) \
  (HANDLER)->Platform.Init = FUNC

/**
 * @brief  Link platform dependent layer functions to handler
 * @param  HANDLER: Pointer to handler
 * @param  FUNC: Function name
 */
#define HLW8110_PLATFORM_LINK_DEINIT(HANDLER, FUNC) \
  (HANDLER)->Platform.DeInit = FUNC

/**
 * @brief  Link platform dependent layer functions to handler
 * @param  HANDLER: Pointer to handler
 * @param  FUNC: Function name
 */
#define HLW8110_PLATFORM_LINK_DELAYMS(HANDLER, FUNC) \
  (HANDLER)->Platform.DelayMs = FUNC

/**
 * @brief  Link platform dependent layer functions to handler
 * @param  HANDLER: Pointer to handler
 * @param  FUNC: Function name
 */
#define HLW8110_PLATFORM_LINK_UART_SEND(HANDLER, FUNC) \
  (HANDLER)->Platform.UART.Send = FUNC

/**
 * @brief  Link platform dependent layer functions to handler
 * @param  HANDLER: Pointer to handler
 * @param  FUNC: Function name
 */
#define HLW8110_PLATFORM_LINK_UART_RECEIVE(HANDLER, FUNC) \
  (HANDLER)->Platform.UART.Receive = FUNC



/**
 ==================================================================================
                        ##### Initialization Functions #####                       
 ==================================================================================
 */

/**
 * @brief  Initializer function
 * @note   This function must be called after initializing platform dependent
 *         layer and before using other functions.
 * @note   This function will reset the device.
 * @param  Handler: Pointer to handler
 * @param  Device: Device type
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_Init(HLW8110_Handler_t *Handler);


/**
 * @brief  Deinitialize function
 * @param  Handler: Pointer to handler
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_DeInit(HLW8110_Handler_t *Handler);



/**
 ==================================================================================
                          ##### Low Level Functions #####                          
 ==================================================================================
 */

/**
 * @brief  Low level read register function
 * @param  Handler: Pointer to handler
 * @param  RegAddr: Register address
 * @param  Data: Pointer to buffer to store data
 * @param  Len: Register data length in bytes
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_ReadRegLL(HLW8110_Handler_t *Handler,
                  uint8_t RegAddr,
                  uint8_t *Data,
                  uint8_t Len);


/**
 * @brief  Low level write register function
 * @param  Handler: Pointer to handler
 * @param  RegAddr: Register address
 * @param  Data: Pointer to data to write
 * @param  Len: Register data length in bytes
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_WriteRegLL(HLW8110_Handler_t *Handler,
                   uint8_t RegAddr,
                   uint8_t *Data,
                   uint8_t Len);



/**
 ==================================================================================
                        ##### Configuration Functions #####                        
 ==================================================================================
 */

/**
 * @brief  Begin function to initialize the device and set the default values
 * @note   This function must be called after initializing platform dependent and
 *         HLW8110_Init functions.
 * 
 * @note   This function will read the coefficients from the device. It is
 *         mandatory to call this function before using other functions such as
 *         HLW8110_GetRmsU, HLW8110_GetRmsIx and etc.
 * 
 * @param  Handler: Pointer to handler
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_Begin(HLW8110_Handler_t *Handler);


/**
 * @brief  Set the ratio of the resistors for current channel A
 * @note   This ration mentioned in the datasheet as K1
 * @param  Handler: Pointer to handler
 * @param  KIA: Ratio of the resistors for current channel A
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetResRatioIA(HLW8110_Handler_t *Handler, float KIA);


/**
 * @brief  Set the ratio of the resistors for current channel B
 * @note   This ration mentioned in the datasheet as K1
 * @param  Handler: Pointer to handler
 * @param  KIA: Ratio of the resistors for current channel B
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetResRatioIB(HLW8110_Handler_t *Handler, float KIB);


/**
 * @brief  Set the ratio of the resistors for voltage channel
 * @note   This ration mentioned in the datasheet as K2
 * @param  Handler: Pointer to handler
 * @param  KU: Ratio of the resistors for voltage channel
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetResRatioU(HLW8110_Handler_t *Handler, float KU);


/**
 * @brief  Set the oscillator frequency
 * @param  Handler: Pointer to handler
 * @param  Freq: Frequency in Hz
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetCLKFreq(HLW8110_Handler_t *Handler, uint32_t Freq);


/**
 * @brief  Set current channel for special measurements
 * @note   The selected channel will be used for special measurements such as
 *         apparent power, power factor, phase angle, instantaneous
 *         apparent power and active power overload
 * 
 * @param  Handler: Pointer to handler
 * @param  Channel: Current channel
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetSpecialMeasurementChannel(HLW8110_Handler_t *Handler);


/**
 * @brief  Enable/Disable the channels
 * @param  Handler: Pointer to handler
 * @param  U: Voltage channel
 * @param  IA: Current channel A
 * @param  IB: Current channel B
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetChannelOnOff(HLW8110_Handler_t *Handler,
                        HLW8110_EnDis_t U, HLW8110_EnDis_t IA, HLW8110_EnDis_t IB);


/**
 * @brief  Set the PGA gain
 * @param  Handler: Pointer to handler
 * @param  U: PGA gain for voltage channel
 * @param  IA: PGA gain for current channel A
 * @param  IB: PGA gain for current channel B
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetPGA(HLW8110_Handler_t *Handler,
               HLW8110_PGA_t U, HLW8110_PGA_t IA, HLW8110_PGA_t IB);

/**
 * @brief  Set the high pass filter for digital signal
 * @param  Handler: Pointer to handler
 * @param  U: Voltage channel
 * @param  IA: Current channel A
 * @param  IB: Current channel B
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetDigitalHighPassFilter(HLW8110_Handler_t *Handler,
                                 HLW8110_EnDis_t U, HLW8110_EnDis_t IA, HLW8110_EnDis_t IB);


/**
 * @brief  Set the PFB and PFA pulses
 * @param  Handler: Pointer to handler
 * @param  PFA: PFA pulse
 * @param  PFB: PFB pulse
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetPFPulse(HLW8110_Handler_t *Handler,
                   HLW8110_EnDis_t PFA, HLW8110_EnDis_t PFB);


/**
 * @brief  Set open drain for SDO pin
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable open drain for SDO pin
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetSDOPinOpenDrain(HLW8110_Handler_t *Handler, HLW8110_EnDis_t Enable);


/**
 * @brief  Set the energy clearance
 * @param  Handler: Pointer to handler
 * @param  PA: Energy clearance for channel A
 * @param  PB: Energy clearance for channel B
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetEnergyClearance(HLW8110_Handler_t *Handler,
                           HLW8110_EnDis_t PA, HLW8110_EnDis_t PB);


/**
 * @brief  Set the data update frequency
 * @param  Handler: Pointer to handler
 * @param  Freq: Data update frequency
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetDataUpdateFreq(HLW8110_Handler_t *Handler,
                          HLW8110_DataUpdateFreq_t Freq);


/**
 * @brief  Set the power factor functionality
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable power factor functionality
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetPowerFactorFunctionality(HLW8110_Handler_t *Handler,
                                    HLW8110_EnDis_t Enable);


/**
 * @brief  Set the waveform data
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable waveform data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetWaveformData(HLW8110_Handler_t *Handler,
                        HLW8110_EnDis_t Enable);


/**
 * @brief  Set the voltage sag detection
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable voltage sag detection
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetVoltageSagDetection(HLW8110_Handler_t *Handler,
                               HLW8110_EnDis_t Enable);


/**
 * @brief  Set the over voltage, current and load detection
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable over voltage and current detection
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetOverVolCarDetection(HLW8110_Handler_t *Handler,
                               HLW8110_EnDis_t Enable);


/**
 * @brief  Set zero crossing detection
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable zero crossing detection
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetZeroCrossingDetection(HLW8110_Handler_t *Handler,
                                 HLW8110_EnDis_t Enable);


/**
 * @brief  Set the peak detection
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable peak detection
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_SetPeakDetection(HLW8110_Handler_t *Handler,
                         HLW8110_EnDis_t Enable);


/**
 ==================================================================================
                             ##### Data Functions #####                            
 ==================================================================================
 */

/**
 * @brief  Get the RMS value of the voltage in V
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetRmsU(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get the RMS value of the current channel A in A
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetRmsIA(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get the RMS value of the current channel B in A
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetRmsIB(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get active power of channel A in W
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetPowerPA(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get active power of channel B in W
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetPowerPB(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get the apparent power of selected channel in W
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetPowerS(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get Energy of channel A in KWH
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetEnergyA(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get Energy of channel B in KWH
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetEnergyB(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get the frequency of the voltage channel in Hz
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetFreqU(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get the power factor of the selected channel
 * @note   The power factor is a value between -1 and 1
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetPowerFactor(HLW8110_Handler_t *Handler, float *Data);


/**
 * @brief  Get phase angle in degrees
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @param  Freq: Frequency of the voltage channel in Hz
 * @note   The phase angle should be 50 or 60 Hz. The other values are invalid
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_GetPhaseAngle(HLW8110_Handler_t *Handler, float *Data, uint32_t Freq);

