#pragma once

#include <nds.h>
#include "CharData.h"
#include "text_utils.h"

class TextBox {
public:
    TextBox(const CharData* font_ptr, text_utils::TextFormat format, int bg_idx);
    ~TextBox();

    // Canvas initialization
    void init_canvas(u8 y_start, u8 y_end, u8 x_start, u8 x_end);
    void clear_tileset();
    // Note: the clear_tilemap function is not exposed to the outside

    // Ring / scroll operations
    void rotate_tiles(s16 tile_cnt);
    void clear_tiles(u8 y_start, u8 y_end);
    void scroll_bg_px(s16 px_cnt);

    // Cursor Manipulation
    void set_cursor_position(u8 x, u8 y);  // Still debating if I wanna expose it at all
    void set_cursor_crlf();

    // Text configuration
    void set_font(const CharData* font_ptr);
    void set_text_format(text_utils::TextFormat text_format);
    void set_color(u8 color);

    // Printing functions
    void push_char(int idx, bool advance);
    void push_ascii_string(const char* text);

    // Canvas data getters
    u32 get_rem_pixels_row();
    u32 get_rem_pixels_col();

private:
    // Canvas Initialization
    void clear_tilemap();

    // Buffer & VRAM tile helpers
    void copy_rows_to_buffer();
    void write_char_to_buffer(u32 char_idx);
    void copy_buffer_to_rows();

    u8 map_head_idx;
    u8 map_tail_idx;

    // Character binary
    const CharData* char_data;

    // Buffers
    u32* tileset_buffer;

    // VRAM Pointers
    u16* bg_map_ptr;
    u16* bg_tile_ptr;

    int bg_idx;

    // Text metadata
    text_utils::TextBounds text_bounds;
    text_utils::TextCursor text_cursor;
    text_utils::TextFormat text_format;
};
