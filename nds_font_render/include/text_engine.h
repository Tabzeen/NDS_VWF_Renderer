#pragma once

#include <nds.h>
#include <array>
#include <cstdint>
#include "CharData.h"

constexpr u8 tile_size_u32 = 8;

class TextEngine {
public:

    // TextFormat is is exposed in order to allow easier connfiguration
    struct TextFormat{
        u8 kerning;         // Additional kerning added to the encoded char. advance    
        u8 space_width;     // How many x pixels to advance on a space 
        u8 line_advance;    // How many y pixels to advance on \n 
        u8 margin;          // Configures the position of the left margin on the canvas in pixels
        u8 color;           // Palette idx color of rendered chars
        bool shadow;        // Should the Shadow be drawn?
    };

    TextEngine(const CharData* char_data_src, u16* bg_map_ptr, u16* bg_tile_ptr);
    ~TextEngine();
    
    // Canvas initialization
    void init_canvas(u8 y_start, u8 y_end, u8 x_start, u8 x_end);
    void clear_tileset();
    // Note: the clear_tilemap function is not exposed to the outside

    // Cursor Manipulation
    void set_cursor_position(u8 x, u8 y);  // Still debating if I wanna expose it at all
    void set_cursor_crlf();  

    // Text configuration
    void set_font(const CharData* char_data_src);
    void set_text_format(TextFormat text_format);
    void set_color(u8 color);

    // Printing functions
    void push_char(int idx, bool advance);
    void push_ascii_string(const char* text);

    // Canvas data getters
    u32 get_rem_pixels_row();
    u32 get_rem_pixels_col();
    u32 get_word_width_px(const char* word);


private:

    struct TextBounds {
        u8 y_start;    
        u8 x_start;

        u8 y_end;
        u8 x_end;

        constexpr u8 y_width() const {return y_end - y_start; }
        constexpr u8 x_width() const {return x_end - x_start; }
    };

    // Stores cursor position in pixels relative to canvas pivot
    struct TextCursor{

        u8 pos_x;
        u8 pos_y;
        
        constexpr u8 tile_x() const { return pos_x >> 3; }
        constexpr u8 tile_y() const { return pos_y >> 3; }

        constexpr u8 stride_x() const { return pos_x & 7; }
        constexpr u8 stride_y() const { return pos_y & 7; }

    };

    // Canvas Initialization
    void clear_tilemap(); 

    // Buffer RW
    void write_char_to_buffer(u32 char_idx, u8 color, bool shadow);
    void copy_rows_to_buffer();
    void copy_buffer_to_rows();


    // Character binary
    const CharData* char_data;

    // Buffers 
    u32* char_wram_row_data;
    u32* tileset_copy;

    // VRAM Pointers 
    u16* bg_map_ptr;
    u16* bg_tile_ptr;   

    // Text metadata
    TextBounds text_bounds; 
    TextFormat text_format; 
    TextCursor text_cursor; 
};