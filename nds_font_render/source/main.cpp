
#include <nds.h>
#include <stdio.h>

#include "CharData.h"
#include "PmdFont.h"
#include "Font2.h"
#include "text_box_scroll.h"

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
	// Important: bgInit does not allow setting seperate global block offsets of Screen and Char data
	// The "Global offset" of 64KB of each is given by DSPCNT in [29:27] and [26:24]
	// IMPORTANT: Libnds does actually not track the DISPCNT register and just always
	// returns the pointer offset from 0x0600 0000, so if we map something to another 
	// Screen block, it returns an invalid address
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

	u16* bg_map_ptr = bgGetMapPtr(main_bg) + 0x8000;
	u16* bg_tile_ptr = bgGetGfxPtr(main_bg);

	TextBoxScroll text_engine (char_data, main_bg, bg_map_ptr, bg_tile_ptr);

	text_engine.init_canvas(0, 4, 0, 31);

	// Define the blue background
	u32 blue_tile = 0x33333333;
	swiCopy(&blue_tile, bgGetGfxPtr(backdrop_bg), 8 | COPY_MODE_FILL | COPY_MODE_WORD);

	iprintf("Hello!");


	int scroll_y = 0;
	int scroll_speed = 2; 

	int state = -1;
	const int NUM_STATES = 3;
	bool trigger_down = 0;

	while(1) {
		scanKeys();
		u16 keys = keysHeld();

		if (keys & KEY_DOWN) {
			scroll_y += scroll_speed;
		}
		if (keys & KEY_UP) {
			scroll_y -= scroll_speed;
		}
		//bgSetScroll(main_bg, 0, scroll_y);


		u16 keys_down = keysDown();

		if (keys_down & KEY_A) {
			state = (state + 1);
			trigger_down = 1;
		}

		if(trigger_down){

			switch (state) {
				case 0:
					// State 0 logic
					text_engine.push_ascii_string("This is what the finished renderer");
					break;
					case 1:
					// State 1 logic
					text_engine.flip_view();
					text_engine.set_cursor_position(0,0);
					text_engine.push_ascii_string("looks like");
					break;
				case 2:
					// State 2 logic
					text_engine.flip_view();
					text_engine.clear_current_view();
					text_engine.set_cursor_position(0,0);
					text_engine.push_ascii_string("line 3");
					break;
			}
			trigger_down = false;
		}

		swiWaitForVBlank();
		bgUpdate();
	}
}
