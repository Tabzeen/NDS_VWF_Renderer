#pragma once 
#include "CharData.h"
#include <array>
#include <cstddef>
#include <nds.h>


namespace text_utils{

    constexpr size_t tile_size_in_u32 = 8;
    constexpr size_t map_entry_size_in_B = 2; 
    constexpr u8 tiles_per_axis = 32; 

    struct TextFormat{
        u8 kerning;         // Additional kerning added to the encoded char. advance    
        u8 space_width;     // How many x pixels to advance on a space 
        u8 line_advance;    // How many y pixels to advance on \n 
        u8 margin;          // Configures the position of the left margin on the canvas in pixels
        u8 color;           // Palette idx color of rendered chars
        bool shadow;        // Should the Shadow be drawn?
    };

    struct TextCursor{
        u8 pos_x;
        u8 pos_y;
        
        constexpr u8 tile_x() const { return pos_x >> 3; }
        constexpr u8 tile_y() const { return pos_y >> 3; }

        constexpr u8 stride_x() const { return pos_x & 7; }
        constexpr u8 stride_y() const { return pos_y & 7; }
    };

    struct TextBounds {
        u8 y_start;    
        u8 x_start;

        u8 y_end;
        u8 x_end;

        constexpr u8 y_width() const {return y_end - y_start; }
        constexpr u8 x_width() const {return x_end - x_start; }
    };


    constexpr u32 expand_byte(u8 byte) {
        u32 val = 0;
        for (int bit = 0; bit < 8; bit++) {
            if (byte & (1 << ( 7 - bit))) {
                val |= (0x1u << (bit * 4));
            }
        }
        return val;
    }

    constexpr auto make_lut() {
        std::array<u32, 256> table{};
        for (int i = 0; i < 256; ++i) {
            table[i] = expand_byte(static_cast<u8>(i));
        }
        return table;
    }

    constexpr auto lut_1b_to_4b = make_lut();

    inline void write_char_to_buffer(TextCursor cursor, u32* tileset_buffer, const CharData* font, u32 char_idx, u8 color_idx, bool shadow){

        u32 char_wram_row_data[3] = {};

        // Dont write invalid Character idx values
        sassert(char_idx < font->char_cnt, "Invalid Character Accessed!");
        //fprintf(stderr, "Addr of Char data: %p \n", char_wram_row_data);
        int arr_steps = font->font_dim / 8;

        // Perform three passes:
        // The first one shifts x by +1 to draw a shadow to the right
        // The second one shifts y by +1 to draw a shadow below
        // The third pass prints the actual character
        for(int pass = 0; pass < 3; pass++){

            bool shadow_off_x = (pass == 0);
            bool shadow_off_y = (pass == 1);

            if(!shadow && pass < 2)
                continue;

            // Iterate over Rows
            for(int i = 0; i < font->font_dim; i++){
                const u8* src_addr = &font->pixels[char_idx * font->char_size_u8 + arr_steps * i];

                // Add start offset to iterator
                u8 offset_i = i + cursor.stride_y() + shadow_off_y;

                // Determine Tile Row Stride
                // Outer Row offset
                u8 row_stride = offset_i >> 3;
                // Inner row offset
                u8 row_off = offset_i % 8;

                // Font size is just an 8b int which represents the "actual" font size and is not the real font size
                //fprintf(stderr, "reading tile data of pointer %p in iteration %i \n", (void*)src_addr, i);
                // 8px sections of a 16px Character
                u8 tile_a = *(src_addr);
                u8 tile_b = *(src_addr + 1);

                // assemble into a larger u32 Char
                u32 ext_char = ((static_cast<u32>(tile_a) << 24) | (static_cast<u32>(tile_b) << 16));

                // shift by the inner tile offset
                ext_char = ext_char >> (cursor.stride_x() + shadow_off_x);

                // iterate over cols 
                for(int j = 0 ; j < 3; j++){

                    // extend 8b -> 32b via LUT and store in 3 registers 
                    // Reverse order for writing to VRAM
                    char_wram_row_data[j] = 
                        lut_1b_to_4b[static_cast<u8>(ext_char >> (tile_size_in_u32 * (3 - j)))];

                    // Set the override mask, to override the shadow values
                    u32 mask = char_wram_row_data[j] * 0xF;

                    // Set Character color, or fix to shadow color
                    char_wram_row_data[j] *= pass < 2 ? 1 : color_idx;

                    // Merge with the tileset WRAM copy
                    tileset_buffer[row_stride * tile_size_in_u32*3 + row_off + 8*j ] = 
                        (tileset_buffer[row_stride * tile_size_in_u32*3 + row_off + 8*j] & ~mask) | char_wram_row_data[j];
                }
            }
        }   
    }

    /* 
        Accepts a cursor x and y position and copies a 3x3 tile section from VRAM to WRAM
        Utilizes the initialized text_meta struct. 
        Expects the Tilemap to be initialized to the set boundary
    */ 
    inline void copy_rows_to_buffer(TextBounds bounds, TextCursor cursor, u16* bg_tile_ptr, u32* tileset_buffer){

        // We need to recast the pointer to 32b, as we store full tile rows
        u32* bg_base_offset = reinterpret_cast<u32*>(bg_tile_ptr);

        // We immediately add one to the curstor postion to skip the zero tile
        size_t cursor_offset = tile_size_in_u32 * (cursor.tile_x() + 1 + cursor.tile_y() * bounds.x_width());
        u32* cpy_offset = bg_base_offset + cursor_offset; 

        // Calculate the max offset for memory safety
        u32* bg_end = bg_base_offset + bounds.x_width() * bounds.y_width() * tile_size_in_u32;  

        const u32 cpy_size = tile_size_in_u32 * 3;

        for(int i = 0; i < 3; i++){
            u32* src = cpy_offset + i * tile_size_in_u32 * bounds.x_width();
            u32* dest = tileset_buffer + i * cpy_size;

            if(src + cpy_size <= bg_end)
                swiCopy(src, dest, cpy_size | COPY_MODE_COPY | COPY_MODE_WORD);
        }

    }

    inline void copy_buffer_to_rows(TextBounds bounds, TextCursor cursor, u16* bg_tile_ptr, u32* tileset_buffer){
        u32* bg_base_offset = reinterpret_cast<u32*>(bg_tile_ptr);

        size_t cursor_offset = tile_size_in_u32 * (cursor.tile_x() + 1 + cursor.tile_y() * bounds.x_width());
        u32* cpy_offset = bg_base_offset + cursor_offset; 

        u32* bg_end = bg_base_offset + bounds.x_width() * bounds.y_width() * tile_size_in_u32;  

        const u32 cpy_size = tile_size_in_u32 * 3;

        for (int i = 0; i < 3; i++) {
            u32* src  = tileset_buffer + i * cpy_size;
            u32* dest = cpy_offset + i * tile_size_in_u32 * bounds.x_width();

            if (dest + cpy_size <= bg_end) {
                swiCopy(src, dest, cpy_size | COPY_MODE_COPY | COPY_MODE_WORD);
            }
        }
    }

    // Safe Version
    inline void copy_buffer_to_rows_safe(TextBounds bounds, TextCursor cursor, u16* bg_tile_ptr, u32* tileset_buffer){
        u32* bg_base_offset = reinterpret_cast<u32*>(bg_tile_ptr);

        // +1 for the reserved tile empty tile
        size_t cursor_offset = tile_size_in_u32 * (cursor.tile_x() + 1 + cursor.tile_y() * bounds.x_width());
        u32* cpy_offset = bg_base_offset + cursor_offset; 

        u32* bg_end = bg_base_offset + bounds.x_width() * bounds.y_width() * tile_size_in_u32;  

        //  
        const u32 tiles_x_max = (bounds.x_width() - cursor.tile_x() < 3) ? (bounds.x_width() - cursor.tile_x()) : 3;
        const u32 tiles_y_max = (bounds.y_width() - cursor.tile_y() < 3) ? (bounds.y_width() - cursor.tile_y()) : 3;
        const u32 cpy_words = tiles_x_max * tile_size_in_u32;


        for (int i = 0; i < tiles_y_max; i++) {

            // The Buffer is always 3 tiles wide
            u32* src  = tileset_buffer + i * (3 * tile_size_in_u32);
            u32* dest = cpy_offset + i * tile_size_in_u32 * bounds.x_width();

            swiCopy(src, dest, cpy_words | COPY_MODE_COPY | COPY_MODE_WORD);
        }
    }


    // NOTE and TODO: This currently clobbers all previous window settings which are set previously in order to assure
    // that the remaining backgrounds remain rendered. If any adjustments are to be made, where we actually want the backgrounds
    // to remain unrendered, we need to change this
    inline void init_window(bool sub, int bg_idx, WINDOW win_mode, TextBounds win_bounds){
        //DISPCNT
        if(!sub){
            windowEnable(win_mode);
            windowSetBounds(win_mode, win_bounds.x_start, win_bounds.y_start, win_bounds.x_end, win_bounds.y_end);
            // Show everything (clobbers previous configuration)
            WIN_IN  |= 0x1F | (0x1F << 8);
            WIN_OUT |= 0x1F | (0x1F << 8);

        } else {
            windowEnableSub(win_mode);
            windowSetBoundsSub(win_mode, win_bounds.x_start, win_bounds.y_start, win_bounds.x_end, win_bounds.y_end);
            SUB_WIN_IN  |= 0x1F | (0x1F << 8);
            SUB_WIN_OUT |= 0x1F | (0x1F << 8);
        }
        
        // Mask out the target background
        bgWindowDisable(bg_idx, WINDOW_OUT); 
    } 

    u32 get_word_width_px(const char* word, TextFormat text_format, CharData* char_data){
        u16 char_cnt = 0;
        u32 word_width = 0;
        while(word[char_cnt] != '\0'){
            // Space might be included with the word
            if(word[char_cnt] == ' ')
                word_width += text_format.space_width;
            else{
                auto char_idx_or_null = char_data->map_fn(word[char_cnt]);
                sassert(char_idx_or_null, "Invalid Character Index accessed!");
                u8 char_idx = char_idx_or_null.value();
                word_width += char_data->strides[char_idx];
            }
            char_cnt++;
        }
        // Add Kerning cursor distance
        word_width += char_cnt * text_format.kerning;

        return word_width;
    }

}