#include "ch32fun.h"

void init_hlw811x();

u32 getVInstant();
u32 getAInstant();
u32 getPInstant();

void setOverVolt(u32 val);
void setOverAmp(u32 val);

u32 getVPeak();
u32 getAPeak();
u32 getPPeak();

u32 getTemp();
void reset_hlw811x();
u16 getIFs();
void setIE(u16 ie_flags);

