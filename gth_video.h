/*****************************************************************************\
     Snes9x - Portable Super Nintendo Entertainment System (TM) emulator.
                This file is licensed under the Snes9x License.
   For further information, consult the LICENSE file in the root directory.
\*****************************************************************************/

// The PPU's state for game-transformer-harness, which reads it through retro_get_memory_data
// (its docs/libretro.md, "Private memory ids"). It only watches: nothing here is in a savestate
// or changes the emulation.

#ifndef _GTH_VIDEO_H_
#define _GTH_VIDEO_H_

#include "port.h"

#define GTH_MEMORY_SNES_CGRAM		0x47540030	// 256 uint16: PPU.CGDATA
#define GTH_MEMORY_SNES_OAM			0x47540031	// 544 bytes: PPU.OAMData
#define GTH_MEMORY_SNES_REGISTERS	0x47540032	// a register row, below, as of now

// A register row: host-order uint16 fields.
enum
{
	GTH_SNES_REGISTER	= 0,	// 52: the last byte written to each of $2100-$2133
	GTH_SNES_BG_SCROLL	= 52,	// 8: BG1's H and V offset, then BG2's to BG4's
	GTH_SNES_MATRIX		= 60,	// 8: M7A-M7D, M7X, M7Y, M7HOFS, M7VOFS
	GTH_SNES_FIXED		= 68,	// the fixed colour, 0bbbbbgggggrrrrr
	GTH_SNES_SPRITES	= 69,	// the first sprite in priority order; bit 15: it moves with the line
	GTH_SNES_FIELD		= 70,	// the interlace field, 0 or 1
	GTH_SNES_FIELDS		= 72	// the last one is 0
};

// The sprites' priority order when SetupOBJ last built the lines' lists, as GTH_SNES_SPRITES.
extern uint16	GthSpriteOrder;

// The current register row, packed into a static buffer.
uint16 * GthPackRegisters (void);

#endif
