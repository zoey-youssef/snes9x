/*****************************************************************************\
     Snes9x - Portable Super Nintendo Entertainment System (TM) emulator.
                This file is licensed under the Snes9x License.
   For further information, consult the LICENSE file in the root directory.
\*****************************************************************************/

#include "snes9x.h"
#include "memmap.h"
#include "ppu.h"
#include "gth_line_log.h"

uint16	GthSpriteOrder;

// The fields RenderLine latches for a line: the scroll and Mode 7 values. While Mode 7 is on,
// the PPU uses the copies S9xPPULatchM7 made for the line, not a later write.
static void PackLatched (uint16 *row)
{
	for (int i = 0; i < 4; i++)
	{
		row[GTH_SNES_BG_SCROLL + i * 2]     = PPU.BG[i].HOffset;
		row[GTH_SNES_BG_SCROLL + i * 2 + 1] = PPU.BG[i].VOffset;
	}

	const bool	mode7 = PPU.BGMode == 7;
	uint16		*m = row + GTH_SNES_MATRIX;
	m[0] = PPU.MatrixA;
	m[1] = PPU.MatrixB;
	m[2] = PPU.MatrixC;
	m[3] = PPU.MatrixD;
	m[4] = mode7 ? PPU.CentreXLatch : PPU.CentreX;
	m[5] = mode7 ? PPU.CentreYLatch : PPU.CentreY;
	m[6] = mode7 ? PPU.M7HOFSLatch : PPU.M7HOFS;
	m[7] = mode7 ? PPU.M7VOFSLatch : PPU.M7VOFS;
}

// The other fields, which S9xUpdateScreen draws with as they are when it runs.
static void PackDrawn (uint16 *row)
{
	for (int i = 0; i < GTH_SNES_BG_SCROLL; i++)
		row[GTH_SNES_REGISTER + i] = Memory.FillRAM[0x2100 + i];

	row[GTH_SNES_FIXED]   = PPU.FixedColourBlue << 10 | PPU.FixedColourGreen << 5 | PPU.FixedColourRed;
	row[GTH_SNES_SPRITES] = GthSpriteOrder;
	row[GTH_SNES_FIELD]   = S9xInterlaceField() ? 1 : 0;
}

uint16 * GthPackRegisters (void)
{
	static uint16	row[GTH_SNES_FIELDS];

	PackLatched(row);
	PackDrawn(row);

	return (row);
}

#define ROWS		SNES_HEIGHT_EXTENDED
#define CAPACITY	65535

static struct
{
	gth_log_header		header;
	uint16				registers[ROWS][GTH_SNES_FIELDS];
	gth_log_line_info	lines[ROWS];
	uint16				cgram[256];
	uint16				vram[0x8000];
	uint16				oam[(512 + 32) / 2];
	gth_log_entry		cgram_writes[CAPACITY];
	gth_log_entry		vram_writes[CAPACITY];
	gth_log_entry		oam_writes[CAPACITY];
}	LineLog;

static void InitLog (void)
{
	gth_log_header	*log = &LineLog.header;

	gth_log_init(log, sizeof(LineLog), FIRST_VISIBLE_LINE, ROWS, GTH_SNES_FIELDS, LineLog.registers[0], LineLog.lines);
	gth_log_init_memory(log, GTH_LOG_PALETTE, sizeof(LineLog.cgram), LineLog.cgram, LineLog.cgram_writes, CAPACITY);
	gth_log_init_memory(log, GTH_LOG_VRAM, sizeof(LineLog.vram), LineLog.vram, LineLog.vram_writes, CAPACITY);
	gth_log_init_memory(log, GTH_LOG_SPRITES, sizeof(LineLog.oam), LineLog.oam, LineLog.oam_writes, CAPACITY);
}

void GthLogReset (void)
{
	if (!LineLog.header.magic)
		InitLog();
	gth_log_reset(&LineLog.header);
}

void GthLogLatch (int row)
{
	// The first line out of forced blank is the first displayed one: the memories are copied as
	// it is queued, with the writes that came before it.
	if (!PPU.ForcedBlanking)
	{
		const void	*memories[GTH_LOG_MEMORIES] = { PPU.CGDATA, Memory.VRAM, NULL, PPU.OAMData };
		gth_log_start(&LineLog.header, memories);
	}

	PackLatched(LineLog.registers[row]);
}

void GthLogDrawn (int first, int last)
{
	for (int row = first; row <= last; row++)
	{
		uint16	*registers = gth_log_line(&LineLog.header, row);
		if (registers)
			PackDrawn(registers);
	}
}

static void LogWrite (int memory, unsigned index, uint16 value)
{
	gth_log_write(&LineLog.header, memory, CPU.V_Counter, CPU.Cycles / ONE_DOT_CYCLE, index, value);
}

void GthLogVRAM (uint32 address)
{
	LogWrite(GTH_LOG_VRAM, address >> 1, READ_WORD(Memory.VRAM + (address & ~1)));
}

void GthLogCGRAM (uint8 index)
{
	LogWrite(GTH_LOG_PALETTE, index, PPU.CGDATA[index]);
}

void GthLogOAM (int address)
{
	LogWrite(GTH_LOG_SPRITES, address >> 1, READ_WORD(PPU.OAMData + (address & ~1)));
}

void * GthLogData (size_t *size)
{
	if (!LineLog.header.magic)
		InitLog();
	*size = sizeof(LineLog);

	return (&LineLog);
}
