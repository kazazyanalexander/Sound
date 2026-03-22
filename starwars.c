/* starwars.c  -  Star Wars Main Theme for EvalBot (LM3S9B92)
 *
 *
 * This version uses BUF_SAMPLES=1024, two separate ping-pong buffers,
 * and a streaming FillBuffer that continues across buffer boundaries
 * so long notes play seamlessly.
 *
 * Integer sine table only - no math library, no FPU needed.           */

#include "inc/lm3s9b92.h"
#include "inc/hw_types.h"
#include "inc/hw_memmap.h"
#include "inc/hw_ints.h"
#include "driverlib/sysctl.h"
#include "driverlib/interrupt.h"
#include "driverlib/gpio.h"
#include "driverlib/udma.h"
#include "sound.h"
#include "starwars.h"

/* --------------------------------------------------------------------------
   Load next note from g_song into streaming state
   Returns FALSE at end of song.
   -------------------------------------------------------------------------- */
static bool_t LoadNext(void)
{
    uint32_t freq;
    uint32_t dur;

    if(g_song[g_noteIdx].dur == 0u)
        return FALSE;

    freq = g_song[g_noteIdx].freq;
    dur  = g_song[g_noteIdx].dur;
    g_noteIdx++;

    /* Phase accumulator: 65536 = one full cycle
       phaseInc = 65536 * freq / SAMPLE_RATE                           */
    if(freq == REST || freq == 0u)
        g_phaseInc = 0u;
    else
        g_phaseInc = (65536u * freq) / SAMPLE_RATE;

    /* Split into tone + articulation gap                               */
    if(dur > NOTE_GAP)
    {
        g_toneLeft = dur - NOTE_GAP;
        g_gapLeft  = NOTE_GAP;
    }
    else
    {
        g_toneLeft = 0u;
        g_gapLeft  = dur;
    }

    /* LED colour per note                                              */
    if(freq == REST || freq == 0u)
        GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE, 0);
    else if(g_noteIdx & 1u)
        GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE, LED_BLUE);
    else
        GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE, LED_RED);

    return TRUE;
}

/* --------------------------------------------------------------------------
   Fill exactly BUF_SAMPLES samples into buf[].
   Streams across note boundaries; phase is preserved between calls.
   Returns FALSE when song is over (buffer padded with silence).
   -------------------------------------------------------------------------- */
static bool_t FillBuf(int16_t *buf)
{
    uint32_t i;   /* write index              */
    uint32_t s;   /* chunk size               */
    uint32_t j;   /* inner loop counter       */
    int32_t  v;   /* sample value             */

    i = 0u;

    while(i < BUF_SAMPLES)
    {
        /* Reload note if current one is exhausted                      */
        if(g_toneLeft == 0u && g_gapLeft == 0u)
        {
            if(!LoadNext())
            {
                /* End of song: silence-pad remainder                   */
                for(j = i; j < BUF_SAMPLES; j++)
                    buf[j] = 0;
                return FALSE;
            }
        }

        /* Tone samples                                                 */
        if(g_toneLeft > 0u)
        {
            s = g_toneLeft;
            if(s > BUF_SAMPLES - i)
                s = BUF_SAMPLES - i;
            g_toneLeft -= s;

            if(g_phaseInc == 0u)
            {
                /* REST */
                for(j = 0u; j < s; j++)
                    buf[i++] = 0;
            }
            else
            {
                for(j = 0u; j < s; j++)
                {
                    v = (int32_t)g_sin[g_phase >> 8];
                    v = (v * AMPLITUDE) / 32767;
                    buf[i++] = (int16_t)v;
                    g_phase  = (g_phase + g_phaseInc) & 0xFFFFu;
                }
            }
        }

        /* Articulation gap                                             */
        if(g_gapLeft > 0u && i < BUF_SAMPLES)
        {
            s = g_gapLeft;
            if(s > BUF_SAMPLES - i)
                s = BUF_SAMPLES - i;
            g_gapLeft -= s;

            for(j = 0u; j < s; j++)
                buf[i++] = 0;
        }
    }

    return TRUE;
}

/* --------------------------------------------------------------------------
   Callbacks: set a bitmask flag — bit 0 = buf[0] free, bit 1 = buf[1] free.
   Using a bitmask means we never lose a callback if both fire quickly.
   -------------------------------------------------------------------------- */
static void CB0(void *p, unsigned long e) { (void)p; (void)e; g_needFill |= 1u; }
static void CB1(void *p, unsigned long e) { (void)p; (void)e; g_needFill |= 2u; }

/* --------------------------------------------------------------------------
   Main
   -------------------------------------------------------------------------- */
int main(void)
{
    uint32_t j;
    uint32_t k;

    SysCtlClockSet(SYSCTL_SYSDIV_4 | SYSCTL_USE_PLL |
                   SYSCTL_OSC_MAIN | SYSCTL_XTAL_16MHZ);

    /* Sound init first: configures GPIOF PF1 for I2S MCLK             */
    SoundInit();
    SoundSetFormat(SAMPLE_RATE, 16, 1);
    SoundVolumeSet(100);
    SoundClassDEn();

    /* LEDs: GPIOF already clocked by SoundInit                        */
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, LED_RED | LED_BLUE);
    GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE, LED_RED);

    /* I2S interrupt vector is hardwired in startup.s                  */
    IntEnable(INT_I2S0);
    IntMasterEnable();

    /* Pre-fill both buffers, then prime both ping-pong DMA channels   */
    g_noteIdx  = 0u;
    g_toneLeft = 0u;
    g_gapLeft  = 0u;
    g_phase    = 0u;
    g_phaseInc = 0u;

    FillBuf(g_buf[0]);
    SoundBufferPlay(g_buf[0], BUF_BYTES, CB0);  /* -> PRIMARY channel   */

    FillBuf(g_buf[1]);
    SoundBufferPlay(g_buf[1], BUF_BYTES, CB1);  /* -> ALTERNATE channel */

    /* Main loop: refill whichever buffer(s) the ISR just freed        */
    while(1)
    {
        if((g_needFill & 1u) && !g_songDone)
        {
            g_needFill &= ~1u;
            if(!FillBuf(g_buf[0]))
                g_songDone = TRUE;
            else
                SoundBufferPlay(g_buf[0], BUF_BYTES, CB0);
        }

        if((g_needFill & 2u) && !g_songDone)
        {
            g_needFill &= ~2u;
            if(!FillBuf(g_buf[1]))
                g_songDone = TRUE;
            else
                SoundBufferPlay(g_buf[1], BUF_BYTES, CB1);
        }

        if(g_songDone)
        {
            /* Flash both LEDs 3 times at end of song                  */
            for(j = 0u; j < 3u; j++)
            {
                GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE,
                             LED_RED | LED_BLUE);
                for(k = 0u; k < 400000u; k++);
                GPIOPinWrite(GPIO_PORTF_BASE, LED_RED | LED_BLUE, 0);
                for(k = 0u; k < 400000u; k++);
            }
            /* Sit quietly after flashing                              */
            while(1) {}
        }
    }
}
