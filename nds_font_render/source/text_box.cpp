#include <nds.h>
#include <array>
#include "CharData.h"
#include "text_utils.h"

#include "text_box.h"


constexpr auto kTilesPerRow = 32;
constexpr auto kTilesPerCol = 24;

TextBox::TextBox(const CharData* font_ptr, text_utils::TextFormat format, int bg_idx){

    this->bg_map_ptr = bgGetMapPtr(bg_idx);
    this->bg_tile_ptr = bgGetGfxPtr(bg_idx);

    this->char_data = font_ptr;

    // Reserve Tilemap copy for a 3x3 block of 8x8 tiles at 4bpp
    tileset_buffer = new u32[3 * 3 * text_utils::tile_size_in_u32];

    // Default values for cursor advance
    this->text_format = format;

    this->text_cursor.pos_x = format.margin;
    this->text_cursor.pos_y = 0;

    this->bg_idx = bg_idx;

    this->map_head_idx = 0;
    this->map_tail_idx = 0;

}

TextBox::~TextBox(){
    delete[] tileset_buffer;
}



// Must have a tile head and tail state
// Bounds are provided as a class member variable
void TextBox::rotate_tiles(u8 tile_cnt){

    //TODO Needs a bounds check so we dont "copy" more tiles than memory is available

    // End of Tilemap memory, so it can be wrapped around back to the start
    const u32 total_tiles = text_utils::tiles_per_axis * text_utils::tiles_per_axis;

    // The 0th tile is reserved for transparency
    u16 tile_idx_acc = 1;
    for(int i = 0; i < tile_cnt; i++){
        for(int j = text_bounds.x_start; j < text_bounds.x_end; j++){
            u32 idx = ((map_tail_idx + i) * text_utils::tiles_per_axis + j) % total_tiles;
            bg_map_ptr[idx] = map_head_idx + tile_idx_acc;
            tile_idx_acc++;
        }
    }

    map_head_idx = (map_head_idx + tile_cnt) % text_utils::tiles_per_axis;
    map_tail_idx = (map_tail_idx + tile_cnt) % text_utils::tiles_per_axis;
}

void TextBox::clear_tiles(u8 y_start, u8 y_end){

    // Needs a bounds check so we dont "copy" more tiles than memory is available

    // End of Tilemap memory, so it can be wrapped around back to the start
    const u32 total_tiles = text_utils::tiles_per_axis * text_utils::tiles_per_axis;

    // The 0th tile is reserved for transparency
    u16 tile_idx_acc = 1;
    for(int i = y_start; i < y_end ; i++){
        for(int j = text_bounds.x_start; j < text_bounds.x_end; j++){
            u32 idx = (i * text_utils::tiles_per_axis + j) % total_tiles;
            bg_map_ptr[idx] = y_start + tile_idx_acc;
            tile_idx_acc++;
        }
    }
}

void TextBox::scroll_bg_px(u8 px_cnt){
    bgScroll(bg_idx, 0, px_cnt);
}


/*
    Initializes the field in which the data is written to
    places the cursor to the start position
*/
// Size is given in tiles
void TextBox::init_canvas(u8 y_start, u8 y_end, u8 x_start, u8 x_end){

    // Check if size is positive
    sassert((y_start < y_end) && (x_start < x_end),
        "Text box size must be positive!");

    // Check bounds against screen tile dimensions
    sassert((y_start < kTilesPerCol) && (y_end <= kTilesPerCol) && (x_start < kTilesPerRow) && (x_end <= kTilesPerRow),
        "Invalid Area. Must fit within screen bounds!");

    sassert((y_end - y_start) * (x_end - x_start) < 1024,
        "Invalid Area. Tile count must fit within 10-bit tile indices!");

    // Populate the metadata
    text_bounds.y_start = y_start;
    text_bounds.y_end = y_end;
    text_bounds.x_start = x_start;
    text_bounds.x_end = x_end;

    map_head_idx = 0;
    map_tail_idx = y_end;

    clear_tilemap();
    clear_tileset();

    // Initialize tilemap entries for the starting canvas region
    const u32 total_tiles = text_utils::tiles_per_axis * text_utils::tiles_per_axis;

    u16 tile_idx_acc = 1;
    for(int i = 0; i < y_end; i++){
        for(int j = x_start; j < x_end; j++){
            u32 idx = (i * text_utils::tiles_per_axis + j) % total_tiles;
            bg_map_ptr[idx] = tile_idx_acc;
            tile_idx_acc++;
        }
    }
    
    // Reset the cursor on the Tileset
    set_cursor_position(text_format.margin, 0);

    // Window bounds are provided as pixel values
    text_utils::TextBounds win_bounds = {
        .y_start = static_cast<u8>(text_bounds.y_start * 8),
        .x_start = static_cast<u8>(text_bounds.x_start * 8),
        .y_end = static_cast<u8>(text_bounds.y_end * 8),
        .x_end = static_cast<u8>(text_bounds.x_end * 8),
    };

    // Initialize the bg window
    // Currently hardcoded to window 0
    // The window needs the real screen position ie the "canvas view" set by the user
    text_utils::init_window(false, bg_idx, WINDOW_0, win_bounds);

}

// Clears the tileset entries. Does not perform a reconstruction
// May be called from outside to clear the canvas
void TextBox::clear_tileset(){

    // Clear the canvas tileset (including reserved tile 0)
    u32 zero_hw = 0;
    u32 clear_words = (text_bounds.x_width() * text_bounds.y_width() + 1) * text_utils::tile_size_in_u32;
    swiCopy(&zero_hw, bg_tile_ptr, clear_words | COPY_MODE_WORD | COPY_MODE_FILL);
}

// Clears the tilemap entries. Does not perform reconstruction
// Should only be called by the initialization and never be used from the outside directly
void TextBox::clear_tilemap(){

    // Clear the entire 32x32 u16 tilemap (2048 bytes = 512 u32 words)
    u32 zero_hw = 0;
    u32 map_words = (text_utils::tiles_per_axis * text_utils::tiles_per_axis) / 2;
    swiCopy(&zero_hw, this->bg_map_ptr, map_words | COPY_MODE_WORD | COPY_MODE_FILL);

}


/*
    PRINTING FUNCTIONS
*/

// Accepts internal char idx. Does not know the ASCII representation of the character
void TextBox::push_char(int idx, bool advance){
    sassert(idx < char_data->char_cnt, "Invalid Char Idx accessed!");

    text_utils::copy_rows_to_buffer(text_bounds, text_cursor, bg_tile_ptr, tileset_buffer);
    text_utils::write_char_to_buffer(text_cursor, tileset_buffer, char_data, idx, text_format.color, text_format.shadow);
    text_utils::copy_buffer_to_rows_safe(text_bounds, text_cursor, bg_tile_ptr, tileset_buffer);

    if(advance){
        u8 idx_stride = char_data->strides[idx] + text_format.kerning;
        // We do a somewhat unnecessary convert here just to convert it back. We might wanna adjust that
        u8 target_stride_x = idx_stride + 8 * text_cursor.tile_x() + text_cursor.stride_x();
        u8 target_y = 8 * text_cursor.tile_y() + text_cursor.stride_y();
        set_cursor_position(target_stride_x, target_y);
    }
}

void TextBox::push_ascii_string(const char* text){
    int i = 0;
    while(text[i] != '\0'){
        if(text[i] == ' '){
            set_cursor_position(text_cursor.pos_x + text_format.kerning + text_format.space_width, text_cursor.pos_y);
        }
        else {
            auto char_idx = char_data->map_fn(static_cast<u8>(text[i]));
            sassert(char_idx, "Invalid Character Index accessed!");
            push_char(*char_idx, true);
        }
        i++;
    }
}

/*
    CURSOR MANIPULATION
*/

void TextBox::set_cursor_position(u8 x, u8 y){

    if(x / 8 >= text_bounds.x_width() || y / 8 >= text_bounds.y_width() )
        sassert(0, "Invalid cursor position!");

    text_cursor.pos_x = x;
    text_cursor.pos_y = y;
}

void TextBox::set_cursor_crlf(){
    // Perform a bounds check
    // If the start of the character is outside the box
    // then its the lib users fault, and it will be just cut off
    // However we need to secure ourselves so the pointer itself is not outside the canvas
    sassert(text_cursor.pos_y + text_format.line_advance < text_bounds.y_width() * 8, "new line out of box bounds!");

    u8 new_cursor_x = text_format.margin;
    u8 new_cursor_y = text_cursor.pos_y + text_format.line_advance;
    set_cursor_position(new_cursor_x, new_cursor_y);

}

/*
    TEXT CONFIGURATION
*/

void TextBox::set_text_format(text_utils::TextFormat text_format){
    this->text_format = text_format;
}

void TextBox::set_font(const CharData* font_ptr){
    this->char_data = font_ptr;
}

void TextBox::set_color(u8 color){
    this->text_format.color = color;
}

/*
    CANVAS DATA GETTERS
*/

u32 TextBox::get_rem_pixels_row(){
    int rem_pixels = 0;
    rem_pixels = (text_bounds.x_width() * 8 - text_cursor.pos_x );
    return rem_pixels;
}


u32 TextBox::get_rem_pixels_col(){
    return text_bounds.y_width() * 8 - text_cursor.pos_y;
}

