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

    this->map_head_row = 0;
    this->map_tail_row = 0;

}

TextBox::~TextBox(){
    delete[] tileset_buffer;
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

    map_head_row = y_start;
    map_tail_row = y_end;

    clear_tilemap();
    clear_tileset();

    // Initialize tilemap entries for the starting canvas region
    const u32 total_tiles = text_utils::tiles_per_axis * text_utils::tiles_per_axis;

    u16 tile_idx_acc = 1;
    for(int i = y_start; i < y_end; i++){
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
    //text_utils::init_window(false, bg_idx, WINDOW_0, win_bounds);

}

// Must have a tile head and tail state
// Bounds are provided as a class member variable

void TextBox::rotate_tiles(s16 tile_cnt){


    s32 direction = tile_cnt > 0 ? 1 : -1;         
    u32 count = tile_cnt * direction;
    u32 wrap_mask = text_utils::tiles_per_axis - 1;  

    sassert(count <= text_bounds.y_width(), "Rotate is larger than total tile count!");

    // The Tail points to the Space after the final assigned map row
    // So if we go in the opposite direction, we have to account for that
    u8 source_idx = tile_cnt > 0 ? map_head_row : (map_tail_row -1) & wrap_mask;
    u8 target_idx = tile_cnt > 0 ? map_tail_row : (map_head_row -1) & wrap_mask;


    fprintf(stderr, "source idx: %i target idx: %i\n", source_idx, target_idx);

    for(int i = 0; i < count; i++){
        for(int j = text_bounds.x_start; j < text_bounds.x_end; j++){
            // The Columns are guranteed to be bounded and dont need to be wrapped
            u32 idx = ((target_idx + i * direction) & wrap_mask) * text_utils::tiles_per_axis + j;
            u32 src_i = ((source_idx + i * direction) & wrap_mask) * text_utils::tiles_per_axis + j;
            bg_map_ptr[idx] = bg_map_ptr[src_i];
        }
    }

    map_head_row = (map_head_row + tile_cnt) & wrap_mask;
    map_tail_row = (map_tail_row + tile_cnt) & wrap_mask;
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

void TextBox::scroll_bg_px(s16 px_cnt){
    bgScroll(bg_idx, 0, px_cnt);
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

    copy_rows_to_buffer();
    write_char_to_buffer(idx);
    copy_buffer_to_rows();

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

namespace {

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

} // namespace


// TEXT BOX RELATED HELPERS 

void TextBox::write_char_to_buffer(u32 char_idx){

    u32 char_wram_row_data[3] = {};

    // Dont write invalid Character idx values
    sassert(char_idx < char_data->char_cnt, "Invalid Character Accessed!");
    int arr_steps = char_data->font_dim / 8;

    // Perform three passes:
    // The first one shifts x by +1 to draw a shadow to the right
    // The second one shifts y by +1 to draw a shadow below
    // The third pass prints the actual character
    for(int pass = 0; pass < 3; pass++){

        bool shadow_off_x = (pass == 0);
        bool shadow_off_y = (pass == 1);

        if(!text_format.shadow && pass < 2)
            continue;

        // Iterate over Rows
        for(int i = 0; i < char_data->font_dim; i++){
            const u8* src_addr = &char_data->pixels[char_idx * char_data->char_size_u8 + arr_steps * i];

            // Add start offset to iterator
            u8 offset_i = i + text_cursor.stride_y() + shadow_off_y;

            // Determine Tile Row Stride
            // Outer Row offset
            u8 row_stride = offset_i >> 3;
            // Inner row offset
            u8 row_off = offset_i % 8;

            // 8px sections of a 16px Character
            u8 tile_a = *(src_addr);
            u8 tile_b = *(src_addr + 1);

            // assemble into a larger u32 Char
            u32 ext_char = ((static_cast<u32>(tile_a) << 24) | (static_cast<u32>(tile_b) << 16));

            // shift by the inner tile offset
            ext_char = ext_char >> (text_cursor.stride_x() + shadow_off_x);

            // iterate over cols 
            for(int j = 0 ; j < 3; j++){

                // extend 8b -> 32b via LUT and store in 3 registers 
                // Reverse order for writing to VRAM
                char_wram_row_data[j] = 
                    lut_1b_to_4b[static_cast<u8>(ext_char >> (text_utils::tile_size_in_u32 * (3 - j)))];

                // Set the override mask, to override the shadow values
                u32 mask = char_wram_row_data[j] * 0xF;

                // Set Character color, or fix to shadow color
                char_wram_row_data[j] *= pass < 2 ? 1 : text_format.color;

                // Merge with the tileset WRAM copy
                tileset_buffer[row_stride * text_utils::tile_size_in_u32*3 + row_off + 8*j ] = 
                    (tileset_buffer[row_stride * text_utils::tile_size_in_u32*3 + row_off + 8*j] & ~mask) | char_wram_row_data[j];
            }
        }
    }   
}

/* 
    Copies a 3x3 tile section (clamped to text_bounds) from VRAM to WRAM
    around the current text_cursor position.
*/ 
void TextBox::copy_rows_to_buffer(){

    // We need to recast the pointer to 32b, as we store full tile rows
    u32* bg_base_offset = reinterpret_cast<u32*>(bg_tile_ptr);

    // We immediately add one to the cursor position to skip the zero tile
    size_t cursor_offset = text_utils::tile_size_in_u32 * (text_cursor.tile_x() + 1 + text_cursor.tile_y() * text_bounds.x_width());
    u32* cpy_offset = bg_base_offset + cursor_offset; 

    const u32 tiles_x_max = (text_bounds.x_width() - text_cursor.tile_x() < 3) ? (text_bounds.x_width() - text_cursor.tile_x()) : 3;
    const u32 tiles_y_max = (text_bounds.y_width() - text_cursor.tile_y() < 3) ? (text_bounds.y_width() - text_cursor.tile_y()) : 3;
    const u32 cpy_words = tiles_x_max * text_utils::tile_size_in_u32;

    for(u32 i = 0; i < tiles_y_max; i++){
        u32* src = cpy_offset + i * text_utils::tile_size_in_u32 * text_bounds.x_width();
        u32* dest = tileset_buffer + i * (3 * text_utils::tile_size_in_u32);

        swiCopy(src, dest, cpy_words | COPY_MODE_COPY | COPY_MODE_WORD);
    }
}

void TextBox::copy_buffer_to_rows(){
    u32* bg_base_offset = reinterpret_cast<u32*>(bg_tile_ptr);

    // +1 for the reserved empty tile
    size_t cursor_offset = text_utils::tile_size_in_u32 * (text_cursor.tile_x() + 1 + text_cursor.tile_y() * text_bounds.x_width());
    u32* cpy_offset = bg_base_offset + cursor_offset; 

    const u32 tiles_x_max = (text_bounds.x_width() - text_cursor.tile_x() < 3) ? (text_bounds.x_width() - text_cursor.tile_x()) : 3;
    const u32 tiles_y_max = (text_bounds.y_width() - text_cursor.tile_y() < 3) ? (text_bounds.y_width() - text_cursor.tile_y()) : 3;
    const u32 cpy_words = tiles_x_max * text_utils::tile_size_in_u32;

    for (u32 i = 0; i < tiles_y_max; i++) {
        // The Buffer is always 3 tiles wide
        u32* src  = tileset_buffer + i * (3 * text_utils::tile_size_in_u32);
        u32* dest = cpy_offset + i * text_utils::tile_size_in_u32 * text_bounds.x_width();

        swiCopy(src, dest, cpy_words | COPY_MODE_COPY | COPY_MODE_WORD);
    }
} 
