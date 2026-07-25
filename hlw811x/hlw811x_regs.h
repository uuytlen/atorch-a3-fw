
typedef enum {
    HLW811X_REG_ADDR_SYSCON       = 0x00, // System Control Register
    HLW811X_REG_ADDR_EMUCON       = 0x01, // Energy Measure Control Register
    HLW811X_REG_ADDR_HFConst      = 0x02, // Pulse Frequency Register
    HLW811X_REG_ADDR_Pastart      = 0x03, // Active Start Power Setting of Channel A
    HLW811X_REG_ADDR_Pbstart      = 0x04, // Active Start Power Setting of Channel B
    HLW811X_REG_ADDR_PAGain       = 0x05, // Channel A Power Gain Calibration Register
    HLW811X_REG_ADDR_PhaseA       = 0x07, // Channel A Phase Calibration Register
    HLW811X_REG_ADDR_PAOS         = 0x0A, // Channel A Active Power Offset Calibration
    HLW811X_REG_ADDR_RmsIAOS      = 0x0E, // Current Channel A RMS Offset Compensation
    HLW811X_REG_ADDR_PSGain       = 0x11, // Apparent power gain calibration
    HLW811X_REG_ADDR_PSOS         = 0x12, // Visual Power Offset Compensation
    HLW811X_REG_ADDR_EMUCON2      = 0x13, // Meter Control Register 2
    HLW811X_REG_ADDR_DCIA         = 0x14, // IA Channel DC offset Correction Register
    HLW811X_REG_ADDR_DCIC         = 0x16, // U Channel DC offset Correction Register
    HLW811X_REG_ADDR_SAGCYC       = 0x17, // Voltage sag period setting
    HLW811X_REG_ADDR_SAGLVL       = 0x18, // Voltage sag threshold setting
    HLW811X_REG_ADDR_OVLVL        = 0x19, // Voltage Overvoltage Threshold Setting
    HLW811X_REG_ADDR_OIALVL       = 0x1A, // Current Channel A Overcurrent Threshold Setting
    HLW811X_REG_ADDR_OPLVL        = 0x1C, // Threshold setting of active power overload
    HLW811X_REG_ADDR_PFCntPA      = 0x20, // Fast Combination Active Pulse Counting of Channel A
    HLW811X_REG_ADDR_Angle        = 0x22, // The angle between current and voltage is selected by command: Current Channel A/B Phase Angle with Voltage Channel
    HLW811X_REG_ADDR_Ufreq        = 0x23, // Voltage Frequency (L Line)
    HLW811X_REG_ADDR_RmsIA        = 0x24, // IARms
    HLW811X_REG_ADDR_RmsU         = 0x26, // URms
    HLW811X_REG_ADDR_PowerFactor  = 0x27, // Power Factor Register, Selected by Command: Channel A/B Power Factor
    HLW811X_REG_ADDR_Energy_PA    = 0x28, // Channel A active power, default to zero after reading, can be configured to zero after reading
    HLW811X_REG_ADDR_PowerPA      = 0x2C, // Active power of channel A, update rate 3.4 Hz, 6.8 Hz, 13.6 Hz, 27.2 Hz
    HLW811X_REG_ADDR_PowerS       = 0x2E, // The apparent power of channel A/B is selected by command. Updating rates of 3.4 Hz, 6.8 Hz, 13.6 Hz and 27.2 Hz
    HLW811X_REG_ADDR_EMUStatus    = 0x2F, // Measurement Status and Check and Register
    HLW811X_REG_ADDR_PeakIA       = 0x30, // Peak of Current Channel A
    HLW811X_REG_ADDR_PeakU        = 0x32, // Peak Value of Voltage Channel U
    HLW811X_REG_ADDR_InstanIA     = 0x33, // Current Channel A Instantaneous Value
    HLW811X_REG_ADDR_InstanU      = 0x35, // Instantaneous Value of Voltage Channel
    HLW811X_REG_ADDR_WaveIA       = 0x36, // Current Channel A Waveform
    HLW811X_REG_ADDR_WaveU        = 0x38, // Voltage Channel Waveform
    HLW811X_REG_ADDR_InstanP      = 0x3C, // Active power instantaneous value, select channel A by Command Or the instantaneous value of active power in channel B
    HLW811X_REG_ADDR_InstanS      = 0x3D, // Depending on the instantaneous power value, channel A is selected by command. Or the instantaneous real power of channel B
    HLW811X_REG_ADDR_SysStatus    = 0x43, // System Status Register
    HLW811X_REG_ADDR_Coeff_chksum = 0x6F, // Coefficient checksum
    HLW811X_REG_ADDR_RmsIAC       = 0x70, // Current Channel A RMS Conversion Coefficient
    HLW811X_REG_ADDR_RmsIBC       = 0x71, // Current Channel B RMS Conversion Coefficient
    HLW811X_REG_ADDR_RmsUC        = 0x72, // U-RMS Conversion Coefficient of Voltage Channel
    HLW811X_REG_ADDR_PowerPAC     = 0x73, // Active Power Conversion Coefficient of Current Channel A
    HLW811X_REG_ADDR_PowerPBC     = 0x74, // Active Power Conversion Coefficient of Current Channel B
    HLW811X_REG_ADDR_PowerSC      = 0x75, // Apparent power conversion coefficient
    HLW811X_REG_ADDR_EnergyAC     = 0x76, // Energy Conversion Coefficient of A Channel
    HLW811X_REG_ADDR_EnergyBC     = 0x77, // Energy Conversion Coefficient of B Channel
    HLW811X_REG_ADDR_Command      = 0xEA, // Command Register
} hlw811x_regs;

typedef enum {
    HLW811X_REG_SYSCON_ADC3ON = 11,
    HLW811X_REG_SYSCON_ADC2ON = 10,
    HLW811X_REG_SYSCON_ADC1ON = 9,
    HLW811X_REG_SYSCON_PGAIB  = 6,
    HLW811X_REG_SYSCON_PGAU   = 3,
    HLW811X_REG_SYSCON_PGAIA  = 0,
} hlw811x_syscon;

typedef enum {
    HLW811X_REG_EMUCON_Tsensor_Step = 14,
    HLW811X_REG_EMUCON_tensor_en    = 13,
    HLW811X_REG_EMUCON_comp_off     = 12,
    HLW811X_REG_EMUCON_Pmode        = 10,
    HLW811X_REG_EMUCON_DC_MODE      = 9,
    HLW811X_REG_EMUCON_ZXD1         = 8,
    HLW811X_REG_EMUCON_ZXD0         = 7,
    HLW811X_REG_EMUCON_HPFIBOFF     = 6,
    HLW811X_REG_EMUCON_HPFIAOFF     = 5,
    HLW811X_REG_EMUCON_HPFUOFF      = 4,
    HLW811X_REG_EMUCON_PBRUN        = 1,
    HLW811X_REG_EMUCON_PARUN        = 0,
} hlw811x_emucon;


typedef enum {
    HLW811X_REG_EMUCON2_SDOCmos   = 12,
    HLW811X_REG_EMUCON2_EPB_CB    = 11,
    HLW811X_REG_EMUCON2_EPB_CA    = 10,
    HLW811X_REG_EMUCON2_DUPSEL    = 8,
    HLW811X_REG_EMUCON2_CHS_IB    = 7,
    HLW811X_REG_EMUCON2_PfactorEN = 6,
    HLW811X_REG_EMUCON2_WaveEN    = 5,
    HLW811X_REG_EMUCON2_SAGEN     = 4,
    HLW811X_REG_EMUCON2_OverEN    = 3,
    HLW811X_REG_EMUCON2_ZxEN      = 2,
    HLW811X_REG_EMUCON2_PeakEN    = 1,
    HLW811X_REG_EMUCON2_VrefSel   = 0,
} hlw811x_emucon2;

typedef enum {
    HLW811X_REG_EMUStatus_Channel_sel = 21,
    HLW811X_REG_EMUStatus_NopldB      = 20,
    HLW811X_REG_EMUStatus_NopldA      = 19,
    HLW811X_REG_EMUStatus_REVPB       = 18,
    HLW811X_REG_EMUStatus_REVPA       = 17,
    HLW811X_REG_EMUStatus_ChksumBusy  = 16,
    HLW811X_REG_EMUStatus_Chksum      = 0,
} hlw811x_emust;

typedef enum {
    HLW811X_REG_SysStatus_clksel = 6,
    HLW811X_REG_SysStatus_WREN   = 5,
    HLW811X_REG_SysStatus_RST    = 0,
} hlw811x_syssta;

typedef enum {
  HLW811X_PGA_1   = 0,
  HLW811X_PGA_2   = 1,
  HLW811X_PGA_4   = 2,
  HLW811X_PGA_8   = 3,
  HLW811X_PGA_16  = 4,
  HLW811X_PGA_NONE = 5
} hlv8110_pga;

/**
 * @brief  Data update frequency
 */
typedef enum {
  HLW811X_DATA_UPDATE_FREQ_3_4HZ = 0,
  HLW811X_DATA_UPDATE_FREQ_6_8HZ = 1,
  HLW811X_DATA_UPDATE_FREQ_13_65HZ = 2,
  HLW811X_DATA_UPDATE_FREQ_27_3HZ = 3
} hlw811x_upd_freq;

/**
 * @brief  Enable/Disable type
 */
typedef enum {
  HLW811X_ENDIS_NOCHANGE = -1,
  HLW811X_ENDIS_DISABLE = 0,
  HLW811X_ENDIS_ENABLE = 1
} hlw811x_endis;

typedef enum {
   HLW811X_INT_DUPD = 1,
   HLW811X_INT_PFA = 1 << 1,
   HLW811X_INT_PFB =  1 << 2,
   HLW811X_INT_PEAO = 1 << 3,
   HLW811X_INT_PEBO = 1 << 4,
   HLW811X_INT_RES = 1 << 5,
   HLW811X_INT_INSTAN = 1 << 6,
   HLW811X_INT_OIA = 1 << 7,
   HLW811X_INT_OIB = 1 << 8,
   HLW811X_INT_OV = 1 << 9,
   HLW811X_INT_OP = 1 << 10,
   HLW811X_INT_SAG = 1 << 11,
   HLW811X_INT_ZX_IA = 1 << 12,
   HLW811X_INT_ZX_IB = 1 << 13,
   HLW811X_INT_ZX_U = 1 << 14,
   HLW811X_INT_LEAK = 1 << 15,
} hlw811x_int;
