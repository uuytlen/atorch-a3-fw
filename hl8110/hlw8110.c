#include "hlw8110_regs.h"
#include "hlw8110.h"

/**
 * @brief  Commands
 */
#define HLW8110_COMMAND_ADDRESS       HLW8110_REG_ADDR_Command
#define HLW8110_COMMAND_WRITE_ENABLE  0xE5
#define HLW8110_COMMAND_WRITE_CLOSE   0xDC
#define HLW8110_COMMAND_CHANNELA      0x5A
#define HLW8110_COMMAND_CHANNELB      0xA5
#define HLW8110_COMMAND_RESET         0x96

/**
 * @brief  CoefReg coefficients
 */
#define HLW8110_VREF                  1.25f

/**
 * @brief  PGA coefficients
 */
static const uint8_t HLW8110_PGA_TABLE[5] = {0x00, 0x01, 0x02, 0x03, 0x04};



/**
 ==================================================================================
                       ##### Private Functions #####
 ==================================================================================
 */

static inline int8_t
HLW8110_WriteRegUART(HLW8110_Handler_t *Handler,
                     uint8_t Address, uint8_t Size, uint8_t *Data)
{
  uint8_t Buffer[7] = {0};
  uint8_t Checksum = 0;
  int8_t Result = 0;

  Buffer[0] = 0xA5;
  Checksum += Buffer[0];

  if (Address == HLW8110_COMMAND_ADDRESS) // Special address for commands
    Buffer[1] = Address;
  else
    Buffer[1] = Address | 0x80;

  Checksum += Buffer[1];

  if (Size > 4)
    return -1;
  for (uint8_t i = 0; i < Size; i++)
  {
    Buffer[i + 2] = Data[i];
    Checksum += Buffer[i + 2];
  }

  Checksum = ~Checksum;
  Buffer[Size + 2] = Checksum;
  Result = Handler->Platform.UART.Send(Buffer, Size + 3);

  return Result;
}

static inline int8_t
HLW8110_ReadRegUART(HLW8110_Handler_t *Handler,
                    uint8_t Address, uint8_t Size, uint8_t *Data)
{
  uint8_t Buffer[5] = {0};
  uint8_t Checksum = 0;
  int8_t Result = 0;

  Buffer[0] = 0xA5;
  Checksum += Buffer[0];

  if (Address == HLW8110_COMMAND_ADDRESS) // Special address for commands
    return -1;
  else
    Buffer[1] = Address & 0x7F;
  Checksum += Buffer[1];

  if (Size > 4)
    return -1;

  Result = Handler->Platform.UART.Send(Buffer, 2);
  if (Result < 0)
    return Result;

  Result = Handler->Platform.UART.Receive(Buffer, Size + 1);
  if (Result < 0)
    return Result;

  for (uint8_t i = 0; i < Size; i++)
  {
    Data[i] = Buffer[i];
    Checksum += Buffer[i];
  }

  Checksum = ~Checksum;
  if (Checksum != Buffer[Size])
    return -100;

  return Result;
}

static int8_t
HLW8110_WriteReg(HLW8110_Handler_t *Handler,
                 uint8_t Address, uint8_t Size, uint8_t *Data)
{
  if (Size == 0 || Size > 2 || !Data)
    return -1;

  return HLW8110_WriteRegUART(Handler, Address, Size, Data);
}

static int8_t
HLW8110_WriteReg16(HLW8110_Handler_t *Handler,
                   uint8_t Address, uint16_t Data)
{
  uint8_t Buffer[2] = {0};
  
  Buffer[0] = (Data >> 8) & 0xFF;
  Buffer[1] = Data & 0xFF;

  return HLW8110_WriteReg(Handler, Address, 2, Buffer);
}

static int8_t
HLW8110_ReadReg(HLW8110_Handler_t *Handler,
                uint8_t Address, uint8_t Size, uint8_t *Data)
{
  if (Size == 0 || Size > 4 || !Data)
    return -1;

  return HLW8110_ReadRegUART(Handler, Address, Size, Data);
}

static int8_t
HLW8110_ReadReg16(HLW8110_Handler_t *Handler,
                  uint8_t Address, uint16_t *Data)
{
  uint8_t Buffer[2] = {0};
  int8_t Result = 0;
  
  Result = HLW8110_ReadReg(Handler, Address, 2, Buffer);
  if (Result < 0)
    return Result;

  *Data = ((uint16_t)Buffer[0] << 8) | ((uint16_t)Buffer[1]);
  return Result;
}

static int8_t
HLW8110_ReadReg24(HLW8110_Handler_t *Handler,
                  uint8_t Address, uint32_t *Data)
{
  uint8_t Buffer[3] = {0};
  int8_t Result = 0;
  
  Result = HLW8110_ReadReg(Handler, Address, 3, Buffer);
  if (Result < 0)
    return Result;

  *Data = ((uint32_t)Buffer[0] << 16) | ((uint32_t)Buffer[1] << 8) |
          ((uint32_t)Buffer[2]);
  return Result;
}

static int8_t
HLW8110_ReadReg32(HLW8110_Handler_t *Handler,
                  uint8_t Address, uint32_t *Data)
{
  uint8_t Buffer[4] = {0};
  int8_t Result = 0;
  
  Result = HLW8110_ReadReg(Handler, Address, 4, Buffer);
  if (Result < 0)
    return Result;

  *Data = ((uint32_t)Buffer[0] << 24) | ((uint32_t)Buffer[1] << 16) |
          ((uint32_t)Buffer[2] << 8)  | ((uint32_t)Buffer[3]);
  return Result;
}

static int8_t
HLW8110_Command(HLW8110_Handler_t *Handler, uint8_t Command)
{
  uint8_t Buffer = Command;
  return HLW8110_WriteReg(Handler, HLW8110_COMMAND_ADDRESS, 1, &Buffer);
}

static inline int8_t
HLW8110_CommandEnableWriteOperation(HLW8110_Handler_t *Handler)
{
  return HLW8110_Command(Handler, HLW8110_COMMAND_WRITE_ENABLE);
}

static inline int8_t
HLW8110_CommandCloseWriteOperation(HLW8110_Handler_t *Handler)
{
  return HLW8110_Command(Handler, HLW8110_COMMAND_WRITE_CLOSE);
}

static inline int8_t
HLW8110_CommandReset(HLW8110_Handler_t *Handler)
{
  return HLW8110_Command(Handler, HLW8110_COMMAND_RESET);
}

static int32_t
HLW8110_24BitTo32Bit(uint32_t Data)
{
  int32_t Res = 0;

  Data &= 0x00FFFFFF;

  // convert three bytes of 2s complement into 24 bit signed integer
  if (Data & 0x00800000)
    Res = 0xFF000000;
  Res |= Data;

  // Res is now a 32-bit signed integer
  return Res;
}



/**
 ==================================================================================
                            ##### Public Functions #####
 ==================================================================================
 */

/**
 * @brief  Initializer function
 * @param  Handler: Pointer to handler
 * @param  Device: Device type
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 *         - HLW8110_INVALID_PARAM: One of parameters is invalid.
 */
HLW8110_Result_t
HLW8110_Init(HLW8110_Handler_t *Handler)
{
  if (!Handler)
    return HLW8110_INVALID_PARAM;

  if (!Handler->Platform.UART.Send || !Handler->Platform.UART.Receive)
    return HLW8110_INVALID_PARAM;

  if (!Handler->Platform.DelayMs)
    return HLW8110_INVALID_PARAM;

  if (Handler->Platform.Init)
  {
    if (Handler->Platform.Init() < 0)
      return HLW8110_FAIL;
  }

  if (HLW8110_CommandReset(Handler) < 0)
    return HLW8110_FAIL;
  Handler->Platform.DelayMs(100);

  return HLW8110_OK;
}


/**
 * @brief  Deinitialize function
 * @param  Handler: Pointer to handler
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_DeInit(HLW8110_Handler_t *Handler)
{
  if (!Handler)
    return HLW8110_INVALID_PARAM;

  if (Handler->Platform.DeInit)
    return ((Handler->Platform.DeInit() >= 0) ? HLW8110_OK : HLW8110_FAIL);

  return HLW8110_OK;
}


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
                  uint8_t Len)
{
  if (!Handler || !Data)
    return HLW8110_INVALID_PARAM;

  if (Len == 0)
    return HLW8110_INVALID_PARAM;

  return ((HLW8110_ReadReg(Handler, RegAddr, Len, Data) >= 0) ? HLW8110_OK : HLW8110_FAIL);
}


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
                   uint8_t Len)
{
  int8_t Result = 0;

  if (!Handler || !Data)
    return HLW8110_INVALID_PARAM;

  if (Len == 0)
    return HLW8110_INVALID_PARAM;

  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg(Handler, RegAddr, Len, Data);
  if (Result < 0)
    return HLW8110_FAIL;
  
  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
HLW8110_Begin(HLW8110_Handler_t *Handler)
{
  Handler->ResCoef.KU = 1.0f;
  Handler->ResCoef.KI = 1.0f;

  Handler->PGA.U = HLW8110_PGA_1;
  Handler->PGA.A = HLW8110_PGA_16;

  Handler->CLKI = 3579545;

  return HLW8110_OK;
}


/**
 * @brief  Set the ratio of the resistors for current channel A
 * @note   This ration mentioned in the datasheet as K1
 * @param  Handler: Pointer to handler
 * @param  KIA: Ratio of the resistors for current channel A
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetResRatioIA(HLW8110_Handler_t *Handler, float KIA)
{
  Handler->ResCoef.KI = KIA;
  return HLW8110_OK;
}


/**
 * @brief  Set the ratio of the resistors for voltage channel
 * @note   This ration mentioned in the datasheet as K2
 * @param  Handler: Pointer to handler
 * @param  KU: Ratio of the resistors for voltage channel
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetResRatioU(HLW8110_Handler_t *Handler, float KU)
{
  Handler->ResCoef.KU = KU;
  return HLW8110_OK;
}


/**
 * @brief  Set the oscillator frequency
 * @param  Handler: Pointer to handler
 * @param  Freq: Frequency in Hz
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 */
HLW8110_Result_t
HLW8110_SetCLKFreq(HLW8110_Handler_t *Handler, uint32_t Freq)
{
  Handler->CLKI = Freq;
  return HLW8110_OK;
}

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
               HLW8110_PGA_t U, HLW8110_PGA_t IA)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_SYSCON, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  if (U < HLW8110_PGA_NONE)
  {
    Reg &= ~(0x07 << HLW8110_REG_SYSCON_PGAU);
    Reg |= (HLW8110_PGA_TABLE[U] << HLW8110_REG_SYSCON_PGAU);
  }

  if (IA < HLW8110_PGA_NONE)
  {
    Reg &= ~(0x07 << HLW8110_REG_SYSCON_PGAIA);
    Reg |= (HLW8110_PGA_TABLE[IA] << HLW8110_REG_SYSCON_PGAIA);
  }

  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_SYSCON, Reg);
  if (Result < 0)
    return HLW8110_FAIL;
  
  Handler->PGA.U = U;
  Handler->PGA.A = IA;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                                 HLW8110_EnDis_t U, HLW8110_EnDis_t IA, HLW8110_EnDis_t IB)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  if (U == HLW8110_ENDIS_ENABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON_HPFUOFF);
  }
  else if (U == HLW8110_ENDIS_DISABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON_HPFUOFF);
  }

  if (IA == HLW8110_ENDIS_ENABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON_HPFIAOFF);
  }
  else if (IA == HLW8110_ENDIS_DISABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON_HPFIAOFF);
  }

  if (IB == HLW8110_ENDIS_ENABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON_HPFIBOFF);
  }
  else if (IB == HLW8110_ENDIS_DISABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON_HPFIBOFF);
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                   HLW8110_EnDis_t PFA, HLW8110_EnDis_t PFB)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  if (PFA == HLW8110_ENDIS_ENABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON_PARUN);
  }
  else if (PFA == HLW8110_ENDIS_DISABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON_PARUN);
  }

  if (PFB == HLW8110_ENDIS_ENABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON_PBRUN);
  }
  else if (PFB == HLW8110_ENDIS_DISABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON_PBRUN);
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


/**
 * @brief  Set open drain for SDO pin
 * @param  Handler: Pointer to handler
 * @param  Enable: Enable/Disable open drain for SDO pin
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_SetSDOPinOpenDrain(HLW8110_Handler_t *Handler, HLW8110_EnDis_t Enable)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  switch (Enable)
  {
  case HLW8110_ENDIS_ENABLE:
    Reg |= (1 << HLW8110_REG_EMUCON2_SDOCmos);
    break;

  case HLW8110_ENDIS_DISABLE:
    Reg &= ~(1 << HLW8110_REG_EMUCON2_SDOCmos);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                           HLW8110_EnDis_t PA, HLW8110_EnDis_t PB)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  if (PA == HLW8110_ENDIS_ENABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON2_EPB_CA);
  }
  else if (PA == HLW8110_ENDIS_DISABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON2_EPB_CA);
  }

  if (PB == HLW8110_ENDIS_ENABLE)
  {
    Reg &= ~(1 << HLW8110_REG_EMUCON2_EPB_CB);
  }
  else if (PB == HLW8110_ENDIS_DISABLE)
  {
    Reg |= (1 << HLW8110_REG_EMUCON2_EPB_CB);
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                          HLW8110_DataUpdateFreq_t Freq)
{
  int8_t Result = 0;
  uint16_t Reg = 0;
  uint16_t Mask = 0;

  switch (Freq)
  {
  case HLW8110_DATA_UPDATE_FREQ_3_4HZ:
    Mask = 0;
    break;

  case HLW8110_DATA_UPDATE_FREQ_6_8HZ:
    Mask = (1 << HLW8110_REG_EMUCON2_DUPSEL);
    break;

  case HLW8110_DATA_UPDATE_FREQ_13_65HZ:
    Mask = (2 << HLW8110_REG_EMUCON2_DUPSEL);
    break;

  case HLW8110_DATA_UPDATE_FREQ_27_3HZ:
    Mask = (3 << HLW8110_REG_EMUCON2_DUPSEL);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Reg &= ~(3 << HLW8110_REG_EMUCON2_DUPSEL);
  Reg |= Mask;
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                                    HLW8110_EnDis_t Enable)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  switch (Enable)
  {
  case HLW8110_ENDIS_ENABLE:
    Reg |= (1 << HLW8110_REG_EMUCON2_PfactorEN);
    break;

  case HLW8110_ENDIS_DISABLE:
    Reg &= ~(1 << HLW8110_REG_EMUCON2_PfactorEN);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                        HLW8110_EnDis_t Enable)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  switch (Enable)
  {
  case HLW8110_ENDIS_ENABLE:
    Reg |= (1 << HLW8110_REG_EMUCON2_WaveEN);
    break;

  case HLW8110_ENDIS_DISABLE:
    Reg &= ~(1 << HLW8110_REG_EMUCON2_WaveEN);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                               HLW8110_EnDis_t Enable)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  switch (Enable)
  {
  case HLW8110_ENDIS_ENABLE:
    Reg |= (1 << HLW8110_REG_EMUCON2_SAGEN);
    break;

  case HLW8110_ENDIS_DISABLE:
    Reg &= ~(1 << HLW8110_REG_EMUCON2_SAGEN);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}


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
                               HLW8110_EnDis_t Enable)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  switch (Enable)
  {
  case HLW8110_ENDIS_ENABLE:
    Reg |= (1 << HLW8110_REG_EMUCON2_OverEN);
    break;

  case HLW8110_ENDIS_DISABLE:
    Reg &= ~(1 << HLW8110_REG_EMUCON2_OverEN);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}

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
                         HLW8110_EnDis_t Enable)
{
  int8_t Result = 0;
  uint16_t Reg = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_EMUCON2, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  switch (Enable)
  {
  case HLW8110_ENDIS_ENABLE:
    Reg |= (1 << HLW8110_REG_EMUCON2_PeakEN);
    break;

  case HLW8110_ENDIS_DISABLE:
    Reg &= ~(1 << HLW8110_REG_EMUCON2_PeakEN);
    break;

  default:
    return HLW8110_INVALID_PARAM;
    break;
  }
  
  Result = HLW8110_CommandEnableWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_WriteReg16(Handler, HLW8110_REG_ADDR_EMUCON2, Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  Result = HLW8110_CommandCloseWriteOperation(Handler);
  if (Result < 0)
    return HLW8110_FAIL;

  return HLW8110_OK;
}
/**
 * @brief  Get active power of channel A in W
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetPowerPA(HLW8110_Handler_t *Handler, float *Data)
{
  int8_t Result = 0;
  uint32_t Reg = 0;
  int32_t RawValue = 0;
  uint16_t CoefReg = 0;
  double ResCoef = 0;
  double PGA = 0;
  double DoubleBuffer = 0;

  Result = HLW8110_ReadReg32(Handler, HLW8110_REG_ADDR_PowerPA, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

  RawValue = *((int32_t*)&Reg);
  CoefReg = Handler->CoefReg.PowerPAC;
  PGA = 16 >> (Handler->PGA.U + Handler->PGA.A);
  ResCoef = Handler->ResCoef.KU * Handler->ResCoef.KI;
  DoubleBuffer = (double)RawValue * (CoefReg / 2147483648.0 / ResCoef * PGA);
  *Data = (float)DoubleBuffer;

  return HLW8110_OK;
}

/**
 * @brief  Get the apparent power of selected channel in W
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetPowerS(HLW8110_Handler_t *Handler, float *Data)
{
  int8_t Result = 0;
  uint32_t Reg = 0;
  int32_t RawValue = 0;
  uint16_t CoefReg = 0;
  double ResCoef = 0;
  double PGA = 0;
  double DoubleBuffer = 0;

  Result = HLW8110_ReadReg32(Handler, HLW8110_REG_ADDR_PowerS, &Reg);
  if (Result < 0)
    return HLW8110_FAIL;

    RawValue = *((int32_t*)&Reg);
    CoefReg = Handler->CoefReg.PowerSC;

    PGA = 16 >> (Handler->PGA.U + Handler->PGA.A);
    ResCoef = Handler->ResCoef.KU * Handler->ResCoef.KI;

    DoubleBuffer = (double)RawValue * (CoefReg / 2147483648.0 / ResCoef * PGA);
    *Data = (float)DoubleBuffer;

  return HLW8110_OK;
}


/**
 * @brief  Get Energy of channel A in KWH
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetEnergyA(HLW8110_Handler_t *Handler, float *Data)
{
  int8_t Result = 0;
  uint32_t RawValue = 0;
  uint16_t CoefReg = 0;
  float ResCoef = 0;
  uint16_t PGA = 0;
  double DoubleBuffer = 0;

  Result = HLW8110_ReadReg24(Handler, HLW8110_REG_ADDR_Energy_PA, &RawValue);
  if (Result < 0)
    return HLW8110_FAIL;

  CoefReg = Handler->CoefReg.EnergyAC;
  PGA = (1 << Handler->PGA.U) * (1 << Handler->PGA.A);
  ResCoef = Handler->ResCoef.KU * Handler->ResCoef.KI;
  DoubleBuffer = (double)RawValue * (CoefReg / 536870912.0 / PGA / 4096 / ResCoef) * Handler->HFconst;
  *Data = (float)DoubleBuffer;

  return HLW8110_OK;
}

/**
 * @brief  Get the frequency of the voltage channel in Hz
 * @param  Handler: Pointer to handler
 * @param  Data: Pointer to store the data
 * @retval HLW8110_Result_t
 *         - HLW8110_OK: Operation was successful.
 *         - HLW8110_FAIL: Failed to send or receive data.
 */
HLW8110_Result_t
HLW8110_GetFreqU(HLW8110_Handler_t *Handler, float *Data)
{
  int8_t Result = 0;
  uint16_t RawValue = 0;

  Result = HLW8110_ReadReg16(Handler, HLW8110_REG_ADDR_Ufreq, &RawValue);
  if (Result < 0)
    return HLW8110_FAIL;

  *Data = Handler->CLKI / 8.0 / RawValue;

  return HLW8110_OK;
}

