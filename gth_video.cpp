/*****************************************************************************\
     Snes9x - Portable Super Nintendo Entertainment System (TM) emulator.
                This file is licensed under the Snes9x License.
   For further information, consult the LICENSE file in the root directory.
\*****************************************************************************/

#include "snes9x.h"
#include "memmap.h"
#include "ppu.h"
#include "gth_video.h"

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
