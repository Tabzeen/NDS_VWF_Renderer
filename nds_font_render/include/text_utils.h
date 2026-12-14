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

    inline u32 get_word_width_px(const char* word, TextFormat text_format, const CharData* char_data){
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