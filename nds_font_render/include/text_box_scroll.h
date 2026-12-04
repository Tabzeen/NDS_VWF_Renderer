#pragma once

#include <nds.h>
#include <array>
#include <cstdint>
#include "CharData.h"
#include "text_utils.h"

constexpr u8 tile_size_in_u32 = 8;
constexpr u8 tile_size_in_u16 = 16;

class TextBoxScroll {
public:


    TextBoxScroll(const CharData* char_data_src, int bg_idx, u16* bg_map_ptr, u16* bg_tile_ptr);
    ~TextBoxScroll();
    
    // Canvas initialization
    void init_canvas(u8 y_start, u8 y_end, u8 x_start, u8 x_end);
    void clear_tileset();
    // Note: the clear_tilemap function is not exposed to the outside

    // Cursor Manipulation
    void set_cursor_position(u8 x, u8 y);  // Still debating if I wanna expose it at all
    void set_cursor_crlf();  

    // Text configuration
    void set_font(const CharData* char_data_src);
    void set_text_format(text_utils::TextFormat text_format);
    void set_color(u8 color);

    // Printing functions
    void push_char(int idx, bool advance);
    void push_ascii_string(const char* text);

    // Canvas data getters
    u32 get_rem_pixels_row();
    u32 get_rem_pixels_col();
    u32 get_word_width_px(const char* word);

    void flip_view();
    void clear_current_view();

private:

    enum BoxView {BOX_FRONT, BOX_BACK};

    // Canvas Initialization
    void clear_tilemap(); 
    // Returns the new scroll offset in tiles
    u8 write_map(u8 y_off, BoxView view, text_utils::TextBounds bounds);

    void clear_view(BoxView view);


    // Character binary
    const CharData* char_data;

    // Buffers 
    u32* tileset_buffer;

    // VRAM Pointers 
    u16* bg_map_ptr;
    u16* bg_tile_ptr_front;   
    u16* bg_tile_ptr_back;   

    int bg_idx;

    // Text metadata
    text_utils::TextBounds text_bounds; 
    text_utils::TextCursor text_cursor; 
    text_utils::TextFormat text_format; 

    BoxView current_view;
    u8 scroll_offset;
};