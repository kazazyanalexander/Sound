# Star Wars Main Theme for EvalBot (LM3S9B92)

A complete implementation of the **Star Wars Main Theme** for the Texas Instruments LM3S9B92 microcontroller, featuring high-quality audio playback through I2S audio output with DMA streaming. The project demonstrates advanced embedded audio techniques including ping-pong buffering, phase-accumulator synthesis, and real-time note streaming.

## 🎵 Features

- **Full Star Wars Main Theme** melody (approximately 45 seconds)
- **I2S audio output** with Class-D amplifier support
- **Ping-pong DMA buffering** for seamless audio playback
- **Integer-only sine wave synthesis** - no floating-point math required
- **Note articulation gaps** for realistic musical phrasing
- **Visual feedback** with RGB LEDs (red/blue) that change color per note
- **End-of-song indication** with LED flashing sequence
- **Configurable sample rate** (16kHz) and bit depth (16-bit)

## 🎛️ Hardware Requirements

### Microcontroller
- **Texas Instruments LM3S9B92** (Stellaris/Energetic ARM Cortex-M3)

### Development Board
- **EK-LM3S9B92 Evaluation Kit** or compatible board with I2S audio interface

### Audio Output
- **I2S Audio DAC** (e.g., TLV320AIC23B or similar) connected via I2S interface
- **Class-D amplifier** for speaker output
- **Speaker** (typically 8Ω, 1-2W)

### LED Indicators
- **Red LED** connected to PF4
- **Blue LED** connected to PF5

### Pin Connections

| Signal | Pin | Function |
|--------|-----|----------|
| I2S MCLK | PF1 | Master Clock (audio codec) |
| I2S SCK | PF2 | Serial Clock / Bit Clock |
| I2S SD | PF3 | Serial Data Output |
| I2S WS | PF0 | Word Select / Left-Right Clock |
| LED Red | PF4 | Visual indicator |
| LED Blue | PF5 | Visual indicator |

## 🛠️ Software Architecture

### Audio Synthesis
The project uses a **phase-accumulator synthesis** method:
- 256-entry sine lookup table (16-bit values, range -32767 to 32767)
- Phase increment calculation: `phaseInc = (65536 * frequency) / sampleRate`
- Sample generation: `sample = (sine[phase>>8] * amplitude) / 32767`
- **No math library required** - all integer operations

### Buffering Strategy
- **Ping-pong double buffering** with two independent buffers
- **uDMA transfers** for efficient I2S output
- **Buffer size**: 1024 samples (2048 bytes) per buffer
- **Callback-driven refill** when a buffer finishes playing

### Note Streaming
- **Continuous streaming** across buffer boundaries
- **Note articulation** with configurable gap (8ms silence between notes)
- **Dynamic note duration** handling (eighth, quarter, half, dotted notes)
- **End-of-song detection** with graceful shutdown

### Song Structure
The Star Wars Main Theme is encoded with:
- **Tempo**: 108 BPM
- **Note durations**: Eighth, quarter, half, dotted quarter, dotted half notes
- **Frequency range**: F4 (349Hz) to C6 (1047Hz)
- **Silence gaps**: 8ms between notes for articulation

## 📁 Project Structure

```
Sound/
├── starwars.c           # Main application with audio synthesis
├── starwars.h           # Header with constants and definitions
├── sound.ld             # Linker script
├── Sound.uvprojx        # Keil uVision project file
├── driverlib/           # StellarisWare driver library
│   ├── dac.c/h          # DAC peripheral functions
│   ├── i2s.c/h          # I2S audio interface
│   ├── udma.c/h         # uDMA controller
│   ├── sysctl.c/h       # System control (clock, etc.)
│   ├── gpio.c/h         # GPIO functions
│   └── sound.c/h        # Sound system abstraction
└── inc/                 # Hardware header files
    ├── lm3s9b92.h       # LM3S9B92 register definitions
    ├── hw_i2s.h         # I2S hardware definitions
    ├── hw_udma.h        # uDMA hardware definitions
    └── hw_types.h       # Common hardware types
```

## 🚀 Getting Started

### 1. Prerequisites
- **Keil MDK-ARM** (uVision 5) with ARM compiler
- **I2S audio DAC** connected to the evaluation board
- **Speaker or headphones** with appropriate amplifier

### 2. Clone and Open
```bash
git clone https://github.com/kazazyanalexander/Sound.git
cd Sound
```
Open `Sound.uvprojx` in Keil uVision.

### 3. Configure Hardware
- Connect the I2S audio DAC to the LM3S9B92 pins (see pin mapping above)
- Connect speakers to the DAC output
- Verify LEDs are connected to PF4 and PF5

### 4. Build and Flash
- Press **F7** to build the project
- Connect JTAG/debugger to the board
- Press **F8** to flash the firmware

### 5. Play!
- Press the reset button or power cycle the board
- The Star Wars Main Theme will begin playing
- Watch the LEDs change color with each note
- At the end, the LEDs will flash 3 times

## 🎼 Song Implementation Details

### Note Encoding
Each note is stored as a structure:
```c
typedef struct { 
    uint32_t freq;  // Frequency in Hz (or REST for silence)
    uint32_t dur;   // Duration in samples
} Note;
```

### Duration Constants
```c
#define BEAT        ((SAMPLE_RATE * 60) / BPM)    // 8888 samples
#define EIGHTH      (BEAT / 2)                    // 4444 samples
#define QUARTER     (BEAT)                        // 8888 samples
#define DOTTED_Q    ((BEAT * 3) / 2)              // 13332 samples
#define HALF        (BEAT * 2)                    // 17776 samples
#define DOTTED_HALF (BEAT * 3)                    // 26664 samples
```

### Frequency Table
```c
#define REST   0u
#define G4     392u
#define C5     523u
#define G5     784u
#define F5     698u
// ... and more notes
```

## 🔧 Customization

### Changing the Song
1. Edit the `g_song` array in `starwars.c`
2. Add your own notes using frequency constants
3. Use duration constants for timing
4. End with `{0u, 0u}` marker

### Adjusting Volume
Modify the `AMPLITUDE` constant (currently 12000, max 32767):
```c
#define AMPLITUDE  12000   // 0-32767, lower = quieter
```

### Changing Tempo
Modify the `BPM` constant (beats per minute):
```c
#define BPM  108   // Star Wars tempo
```

### Modifying Articulation
Adjust the `NOTE_GAP` constant (currently 8ms):
```c
#define NOTE_GAP  ((SAMPLE_RATE * 8) / 1000)   // 128 samples at 16kHz
```

## 🎯 Performance Characteristics

- **CPU Usage**: ~5-10% during playback (DMA handles most audio transfer)
- **Memory Usage**: 
  - 4KB for ping-pong buffers (2 × 1024 × 16-bit)
  - 2KB for sine table (256 × 16-bit)
  - ~1KB for song data (50+ notes)
- **Sample Rate**: 16kHz (standard for speech/music playback)
- **Bit Depth**: 16-bit mono

## 🐛 Troubleshooting

| Problem | Possible Solution |
|---------|-------------------|
| No audio output | Check I2S connections, verify DAC power, check amplifier |
| Distorted sound | Reduce AMPLITUDE, check power supply, verify I2S clock timing |
| Audio cuts out | Verify uDMA configuration, check buffer size (must be ≤1024 samples) |
| Wrong notes playing | Check system clock frequency (should be 50MHz), verify sample rate |
| LEDs not flashing | Check PF4/PF5 connections, verify GPIO configuration |
| Song stops early | Check end-of-song marker (0,0), verify buffer refill callbacks |

## 📚 Technical Details

### Audio Synthesis Method
- **Phase Accumulator**: 16-bit (0-65535) representing one sine cycle
- **Phase Increment**: `(65536 × frequency) / sampleRate`
- **Amplitude Scaling**: `(sine[phase>>8] × amplitude) / 32767`

### DMA Configuration
- **Channel**: uDMA channel for I2S transmit
- **Transfer Size**: 1024 samples (2048 bytes) max per buffer
- **Mode**: Ping-pong alternating buffers
- **Triggers**: I2S transmit FIFO half-empty

### Interrupt Handling
- **I2S Interrupt**: When buffer completes, callback flags need for refill
- **Thread-safe**: Interrupt-safe flag setting, main loop processes refills
- **No blocking**: Main loop runs continuously, no delays

## 📖 References

- [LM3S9B92 Datasheet](https://www.ti.com/product/LM3S9B92)
- [StellarisWare I2S Guide](https://www.ti.com/lit/pdf/spmu014)
- [ARM Cortex-M3 Technical Reference Manual](https://developer.arm.com/documentation/ddi0337/e)
- [uDMA Controller Guide](https://www.ti.com/lit/pdf/spmu014)

## 🙏 Acknowledgments

- **John Williams** for the original Star Wars Main Theme
- **Texas Instruments** for the Stellaris microcontroller series
- **ARM** for the Cortex-M3 architecture

## 📝 License

Based on Texas Instruments StellarisWare examples. Original copyright:
- Copyright (c) 2009-2011 Texas Instruments Incorporated
- All rights reserved

Software provided "AS IS" with no warranties.

---

**Note**: This project demonstrates advanced embedded audio techniques and is suitable for learning about:
- I2S audio interfaces
- DMA streaming
- Real-time audio synthesis
- Interrupt handling
- Embedded systems programming

For educational purposes only. Star Wars theme is property of Lucasfilm/Disney.
