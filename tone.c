
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "inc/lm3s9b92.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/interrupt.h"
#include "driverlib/gpio.h"
#include "driverlib/udma.h"
#include "sound.h"

#define SAMPLE_RATE       16000
#define TONE_FREQ         300
#define AMPLITUDE         10000
#define CYCLES_PER_BUFFER 10
#define LED_RED           GPIO_PIN_4
#define LED_BLUE          GPIO_PIN_5

static int16_t g_pi16ToneBuffer[1024];
static uint32_t g_ulBufferLen;
static volatile uint32_t g_ulBufferDone = 0;

tDMAControlTable sDMAControlTable[64] __attribute__ ((aligned(1024)));

static void SoundCallback(void *pvBuffer, unsigned long ulEvent)
{
    g_ulBufferDone = 1;
    // Temporarily toggle RED (PF4=0x10) to prove ISR fires
    GPIO_PORTF_DATA_R ^= 0x10;
}

int main(void)
{
    uint32_t i;
    uint32_t samplesPerCycle;
    uint32_t totalSamples;
    double dStep;

    //
    // 1. Clock
    //
    SysCtlClockSet(SYSCTL_SYSDIV_4 | SYSCTL_USE_PLL |
                   SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    //
    // 2. Sound first — SoundInit touches GPIOF for I2S MCLK on PF1
    //
    SoundInit();
    SoundSetFormat(SAMPLE_RATE, 16, 1);
    SoundVolumeSet(100);
    SoundClassDEn();

    //
    // 3. LEDs — GPIOF already enabled by SoundInit, just configure pins
    //    PF1 = I2S MCLK (leave alone), PF4+PF5 = LEDs
    //
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, LED_RED | LED_BLUE);
    GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE, LED_RED);

    //
    // 4. Build sine wave
    //
    samplesPerCycle = SAMPLE_RATE / TONE_FREQ;       // 53
    totalSamples    = samplesPerCycle * CYCLES_PER_BUFFER; // 530
    g_ulBufferLen   = totalSamples * sizeof(int16_t); // 1060 bytes
    dStep = (2.0 * 3.14159265) / samplesPerCycle;
    for(i = 0; i < totalSamples; i++)
        g_pi16ToneBuffer[i] = (int16_t)(sin(dStep * i) * AMPLITUDE);

    //
    // 5. Interrupts — vector already in startup.s, just unmask
    //
    IntEnable(INT_I2S0);
    IntMasterEnable();

    //
    // 6. Prime both ping-pong buffers
    //
    SoundBufferPlay(g_pi16ToneBuffer, g_ulBufferLen, SoundCallback);
    SoundBufferPlay(g_pi16ToneBuffer, g_ulBufferLen, SoundCallback);

    //
    // 7. Main loop re-queues on callback signal
    //
    while(1)
    {
        if(g_ulBufferDone)
        {
            g_ulBufferDone = 0;
            SoundBufferPlay(g_pi16ToneBuffer, g_ulBufferLen, SoundCallback);
        }
    }
}