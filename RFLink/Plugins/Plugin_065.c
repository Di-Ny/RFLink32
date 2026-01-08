//#######################################################################################################
//##                    This Plugin is only for use with the RFLink software package                   ##
//##                                     Plugin-065: Chacon DIO                                        ##
//#######################################################################################################
/*********************************************************************************************\
 * This plugin takes care of receiving from Chacon DIO door/window sensors
 *
 * Author  (present)  : StormTeam 2018..2020 - Marc RIVES (aka Couin3)
 * Support (present)  : https://github.com/couin3/RFLink
 * Contributor        : User contribution for Chacon DIO protocol
 * License            : This code is free for use in any open source project when this header is included.
 *                      Usage of any parts of this code in a commercial application is prohibited!
 *********************************************************************************************
 * Technical data:
 * Chacon DIO door/window sensors use OOK encoding with Manchester-like timing
 *
 * Timing:
 * - Short pulse: ~500us (range 400-700us)
 * - Long pulse:  ~1500us (range 1200-1800us)
 *
 * Encoding (OOK):
 * - Bit 0: Short pulse + Long gap
 * - Bit 1: Long pulse + Short gap
 *
 * Packet structure:
 * - Sync pulse followed by data
 * - 24 bits total: 20-bit address + 4-bit command
 * - 49 pulses expected (1 sync + 24 bits * 2 pulses)
 *
 * Commands (4 bits):
 * - 0x1 = OPEN
 * - 0x2 = CLOSED
 * - 0x4 = TAMPER
 * - 0x8 = LOW_BATTERY
 *
 * Sample:
 * 20;XX;Chacon;ID=12345;SWITCH=1;CMD=ON;   (door open)
 * 20;XX;Chacon;ID=12345;SWITCH=2;CMD=OFF;  (door closed)
 \*********************************************************************************************/
#define CHACON_DIO_PLUGIN_ID 065
#define PLUGIN_DESC_065 "Chacon DIO"

// Pulse count: sync + 24 bits * 2 pulses = 49 pulses (allow 48-52 for tolerance)
#define CHACON_DIO_PULSECOUNT_MIN 48
#define CHACON_DIO_PULSECOUNT_MAX 52

// Timing thresholds in microseconds
#define CHACON_DIO_SHORT_MIN_D 400   // ~512us nominal
#define CHACON_DIO_SHORT_MAX_D 750   // ~512us nominal
#define CHACON_DIO_LONG_MIN_D  1100  // ~1536us nominal
#define CHACON_DIO_LONG_MAX_D  1900  // ~1536us nominal

// Commands
#define CHACON_CMD_OPEN        0x1
#define CHACON_CMD_CLOSED      0x2
#define CHACON_CMD_TAMPER      0x4
#define CHACON_CMD_LOW_BATTERY 0x8

#ifdef PLUGIN_065
#include "../4_Display.h"

boolean Plugin_065(byte function, const char *string)
{
   // Check pulse count range
   if (RawSignal.Number < CHACON_DIO_PULSECOUNT_MIN || RawSignal.Number > CHACON_DIO_PULSECOUNT_MAX)
      return false;

   // Calculate timing thresholds based on multiply factor
   const long CHACON_SHORT_MIN = CHACON_DIO_SHORT_MIN_D / RawSignal.Multiply;
   const long CHACON_SHORT_MAX = CHACON_DIO_SHORT_MAX_D / RawSignal.Multiply;
   const long CHACON_LONG_MIN = CHACON_DIO_LONG_MIN_D / RawSignal.Multiply;
   const long CHACON_LONG_MAX = CHACON_DIO_LONG_MAX_D / RawSignal.Multiply;

   unsigned long bitstream = 0L;
   byte bitcount = 0;

   //==================================================================================
   // Decode the signal - skip first pulse (sync)
   // Each bit is encoded as 2 pulses (pulse + gap)
   // Short-Long = 0, Long-Short = 1
   //==================================================================================
   for (byte x = 1; x < RawSignal.Number - 1 && bitcount < 24; x += 2)
   {
      int pulse = RawSignal.Pulses[x];
      int gap = RawSignal.Pulses[x + 1];

      // Check for Short pulse + Long gap = 0
      if (pulse >= CHACON_SHORT_MIN && pulse <= CHACON_SHORT_MAX &&
          gap >= CHACON_LONG_MIN && gap <= CHACON_LONG_MAX)
      {
         bitstream = (bitstream << 1); // bit 0
         bitcount++;
      }
      // Check for Long pulse + Short gap = 1
      else if (pulse >= CHACON_LONG_MIN && pulse <= CHACON_LONG_MAX &&
               gap >= CHACON_SHORT_MIN && gap <= CHACON_SHORT_MAX)
      {
         bitstream = (bitstream << 1) | 0x1; // bit 1
         bitcount++;
      }
      else
      {
         // Invalid timing - not a Chacon DIO signal
         return false;
      }
   }

   // Need exactly 24 bits
   if (bitcount != 24)
      return false;

   //==================================================================================
   // Prevent repeating signals from showing up
   //==================================================================================
   if ((SignalHash != SignalHashPrevious) || ((RepeatingTimer + 500) < millis()) || (SignalCRC != bitstream))
   {
      // not seen the RF packet recently
      if (bitstream == 0)
         return false;

      SignalCRC = bitstream;
   }
   else
   {
      // already seen the RF packet recently
      return true;
   }

   //==================================================================================
   // Extract address (20 bits) and command (4 bits)
   //==================================================================================
   unsigned long address = (bitstream >> 4) & 0x0FFFFF;
   byte command = bitstream & 0x0F;

   //==================================================================================
   // Output - Display meaningful states for door sensors
   // Command codes: 0x1=OPEN, 0x2=CLOSED, 0x4=TAMPER, 0x8=LOW_BATTERY
   // SWITCH shows raw command code (01, 02, 04, 08)
   // CMD: ON=alert state (open/tamper), OFF=normal state (closed)
   //==================================================================================
   display_Header();
   display_Name(PSTR("Chacon"));
   display_IDn(address, 6);        // 20-bit address as 6 hex chars
   display_SWITCH(command);        // Raw command as hex (01, 02, 04, 08)

   // Determine CMD state: OFF = closed/normal, ON = open/tamper/alert
   byte cmd_state;
   if (command & CHACON_CMD_CLOSED)
      cmd_state = CMD_Off;         // Door closed = OFF (normal)
   else if (command & CHACON_CMD_TAMPER)
      cmd_state = CMD_Unknown;     // Tamper detected = UNKNOWN (special alert)
   else
      cmd_state = CMD_On;          // Door open or other = ON (alert)

   display_CMD(CMD_Single, cmd_state);

   // Show battery status if LOW_BATTERY flag is set
   if (command & CHACON_CMD_LOW_BATTERY)
      display_BAT(false);          // BAT=LOW

   display_Footer();

   //==================================================================================
   RawSignal.Repeats = true; // suppress repeats of the same RF packet
   RawSignal.Number = 0;
   return true;
}
#endif // PLUGIN_065
