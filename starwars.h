
#include <stdint.h>
/* --------------------------------------------------------------------------
   C89 bool
   -------------------------------------------------------------------------- */
typedef unsigned char bool_t;
#define TRUE  1
#define FALSE 0

/* --------------------------------------------------------------------------
   Audio / timing
   -------------------------------------------------------------------------- */
#define SAMPLE_RATE     16000u
#define AMPLITUDE       12000
#define BPM             108u

/* uDMA hard limit = 1024 items. 16-bit mono: driver does byteLen>>1.
   So max bytes = 2048, max samples = 1024. Do NOT increase this.      */
#define BUF_SAMPLES     1024u
#define BUF_BYTES       (BUF_SAMPLES * 2u)   /* 2048 bytes */

#define BEAT        ((SAMPLE_RATE * 60u) / BPM)    /* 8888 samples     */
#define EIGHTH      (BEAT / 2u)                     /* 4444             */
#define QUARTER     (BEAT)                           /* 8888             */
#define DOTTED_Q    ((BEAT * 3u) / 2u)              /* 13332            */
#define HALF        (BEAT * 2u)                      /* 17776            */
#define DOTTED_HALF (BEAT * 3u)                      /* 26664            */

/* 8 ms silence gap between notes for articulation                     */
#define NOTE_GAP    ((SAMPLE_RATE * 8u) / 1000u)   /* 128 samples      */

/* --------------------------------------------------------------------------
   LEDs
   -------------------------------------------------------------------------- */
#define LED_RED   GPIO_PIN_4
#define LED_BLUE  GPIO_PIN_5

/* --------------------------------------------------------------------------
   Note frequencies (Hz)
   -------------------------------------------------------------------------- */
#define REST   0u
#define F4     349u
#define G4     392u
#define GS4    415u
#define A4     440u
#define AS4    466u
#define B4     494u
#define C5     523u
#define CS5    554u
#define D5     587u
#define DS5    622u
#define E5     659u
#define F5     698u
#define FS5    740u
#define G5     784u
#define GS5    831u
#define A5     880u
#define C6     1047u

/* --------------------------------------------------------------------------
   256-entry sine table, peak = 32767
   sin_table[i] = round(32767 * sin(2*pi*i/256))
   -------------------------------------------------------------------------- */
static const int16_t g_sin[256] =
{
       0,   804,  1608,  2410,  3212,  4011,  4808,  5602,
    6393,  7179,  7962,  8739,  9512, 10278, 11039, 11793,
   12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
   18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
   23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
   27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
   30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
   32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
   32767, 32757, 32728, 32678, 32609, 32521, 32412, 32285,
   32137, 31971, 31785, 31580, 31356, 31113, 30852, 30571,
   30273, 29956, 29621, 29268, 28898, 28510, 28105, 27683,
   27245, 26790, 26319, 25832, 25329, 24811, 24279, 23731,
   23170, 22594, 22005, 21403, 20787, 20159, 19519, 18868,
   18204, 17530, 16846, 16151, 15446, 14732, 14010, 13279,
   12539, 11793, 11039, 10278,  9512,  8739,  7962,  7179,
    6393,  5602,  4808,  4011,  3212,  2410,  1608,   804,
       0,  -804, -1608, -2410, -3212, -4011, -4808, -5602,
   -6393, -7179, -7962, -8739, -9512,-10278,-11039,-11793,
  -12539,-13279,-14010,-14732,-15446,-16151,-16846,-17530,
  -18204,-18868,-19519,-20159,-20787,-21403,-22005,-22594,
  -23170,-23731,-24279,-24811,-25329,-25832,-26319,-26790,
  -27245,-27683,-28105,-28510,-28898,-29268,-29621,-29956,
  -30273,-30571,-30852,-31113,-31356,-31580,-31785,-31971,
  -32137,-32285,-32412,-32521,-32609,-32678,-32728,-32757,
  -32767,-32757,-32728,-32678,-32609,-32521,-32412,-32285,
  -32137,-31971,-31785,-31580,-31356,-31113,-30852,-30571,
  -30273,-29956,-29621,-29268,-28898,-28510,-28105,-27683,
  -27245,-26790,-26319,-25832,-25329,-24811,-24279,-23731,
  -23170,-22594,-22005,-21403,-20787,-20159,-19519,-18868,
  -18204,-17530,-16846,-16151,-15446,-14732,-14010,-13279,
  -12539,-11793,-11039,-10278, -9512, -8739, -7962, -7179,
   -6393, -5602, -4808, -4011, -3212, -2410, -1608,  -804
};

/* --------------------------------------------------------------------------
   Song
   -------------------------------------------------------------------------- */
typedef struct { uint32_t freq; uint32_t dur; } Note;

static const Note g_song[] =
{
    {G4,   EIGHTH},      {G4,   EIGHTH},      {G4,   EIGHTH},
    {C5,   DOTTED_HALF}, {G5,   DOTTED_HALF},
    {F5,   EIGHTH},      {E5,   EIGHTH},       {D5,   EIGHTH},
    {C6,   HALF},        {G5,   QUARTER},
    {F5,   EIGHTH},      {E5,   EIGHTH},       {D5,   EIGHTH},
    {C6,   HALF},        {G5,   QUARTER},
    {F5,   EIGHTH},      {E5,   EIGHTH},       {F5,   EIGHTH},
    {D5,   HALF},
    {G4,   EIGHTH},      {G4,   EIGHTH},
    {C5,   DOTTED_HALF}, {G5,   DOTTED_HALF},
    {F5,   EIGHTH},      {E5,   EIGHTH},       {D5,   EIGHTH},
    {C6,   HALF},        {G5,   QUARTER},
    {F5,   EIGHTH},      {E5,   EIGHTH},       {D5,   EIGHTH},
    {C6,   HALF},        {G5,   QUARTER},
    {F5,   EIGHTH},      {E5,   EIGHTH},       {F5,   EIGHTH},
    {D5,   DOTTED_HALF},
    {G4,   EIGHTH},      {A4,   EIGHTH},
    {AS4,  DOTTED_Q},    {AS4,  EIGHTH},       {C5,   QUARTER},
    {G4,   EIGHTH},      {A4,   EIGHTH},
    {C5,   DOTTED_Q},    {G5,   EIGHTH},       {FS5,  QUARTER},
    {F5,   EIGHTH},      {E5,   EIGHTH},
    {DS5,  QUARTER},     {D5,   QUARTER},      {DS5,  QUARTER},
    {REST, EIGHTH},
    {AS4,  EIGHTH},      {DS5,  DOTTED_Q},     {D5,   EIGHTH},
    {CS5,  QUARTER},     {C5,   EIGHTH},       {B4,   EIGHTH},
    {C5,   EIGHTH},
    {REST, EIGHTH},      {F4,   EIGHTH},
    {GS4,  DOTTED_Q},    {F4,   EIGHTH},       {A4,   HALF},
    {C5,   DOTTED_Q},    {A4,   EIGHTH},       {C5,   HALF},
    {0u,   0u}           /* end marker */
};

/* Two completely separate buffers - one per ping-pong DMA channel     */
static int16_t g_buf[2][BUF_SAMPLES];

static uint32_t g_noteIdx    = 0u;  /* index into g_song[]             */
static uint32_t g_toneLeft   = 0u;  /* tone samples remaining          */
static uint32_t g_gapLeft    = 0u;  /* gap samples remaining           */
static uint32_t g_phase      = 0u;  /* 16-bit phase accumulator        */
static uint32_t g_phaseInc   = 0u;  /* phase step per sample           */

/* Which buffer slot needs refilling (0 or 1).
   Use a simple 2-deep queue to handle both callbacks firing close together. */
static volatile uint32_t g_needFill  = 0u;  /* bitmask: bit0=buf0, bit1=buf1 */
static bool_t            g_songDone  = FALSE;