
#include <nds.h>
#include <stdio.h>

#include "CharData.h"
#include "PmdFont.h"
#include "Font2.h"
#include "text_box.h"

//---------------------------------------------------------------------------------
int main(void) {
//---------------------------------------------------------------------------------

	consoleDemoInit();
	consoleDebugInit(DebugDevice_NOCASH);

	// Set the DISPCNT register to
	// Graphics Display mux'd to the 2D Engines
	// BG Mode [2-0] set to 0 for BG 0
	// Set Tile data to the first 64KB block and Screen data to the second 64KB block
	videoSetMode(MODE_0_2D | DISPLAY_BG0_ACTIVE | DISPLAY_CHAR_BASE(0) | DISPLAY_SCREEN_BASE(1));

	// Set WVRAMCNT -> VRAM-A MST to 1 which corresponds to Graphics engine A's BG assignment and mapped to 0x06000000
	// Which is the fist slot, taking up the first 128KB of the 512KB of VRAM
	vramSetBankA(VRAM_A_MAIN_BG);

	// Create a bg libnds struct which stores configured bg params and inits the bg
	// Writes to the BGxCNT register
	// layer = Prioirty, 4bpp = Color Mode, Size = Screen Size, Map and tile base = Chapter 5.2.3.1
	// Note: Global 64KB offsets for Screen and Char data are configured via DISPCNT
	// in videoSetMode() above. BlocksDS's libnds reads DISPCNT internally in
	// bgGetMapPtr() and bgGetGfxPtr(), so no manual pointer offset is needed.
	int main_bg = bgInit(0, BgType_Text4bpp, BgSize_T_256x256, 0, 0);
	// Neutral text bg to make the shadows visible
	int backdrop_bg= bgInit(1, BgType_Text4bpp, BgSize_T_256x256, 1, 1);

	// Define the palette colors for testing
	*(BG_PALETTE + 1) = 0x0000;
	*(BG_PALETTE + 2) = 0xFFFF;
	*(BG_PALETTE + 3) = 0x06 | 0x10 << 5 | 0x08 << 10;
	*(BG_PALETTE + 4) = 0x1F | 0x00 << 5 | 0x00 << 10;


	const CharData* char_data = &Fonts::PmdFont::Data;
	const CharData* font2 = &Fonts::Font2::Data;

	text_utils::TextFormat format = {
		.kerning = 1,
		.space_width = 4,
		.line_advance = 12,
		.margin = 4,
		.color = 2,
		.shadow = true
	};

	TextBox text_engine (char_data, format, main_bg);

	text_engine.init_canvas(4, 6, 0, 31);

	// Define the blue background
	u32 blue_tile = 0x33333333;
	swiCopy(&blue_tile, bgGetGfxPtr(backdrop_bg), 8 | COPY_MODE_FILL | COPY_MODE_WORD);

	printf("Hello!");

	text_engine.push_ascii_string("This is what the finished renderer");

	while(1) {
		scanKeys();
		u16 keys = keysHeld();

		if (keys & KEY_DOWN) {
		}
		if (keys & KEY_UP) {
		}


		u16 keys_down = keysDown();

		if (keys_down & KEY_A) {
			text_engine.rotate_tiles(2);
		}

		swiWaitForVBlank();
		bgUpdate();
	}
}
