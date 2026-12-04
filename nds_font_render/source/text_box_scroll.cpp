
#include <nds.h>
#include <stdio.h> 
#include <string.h>
#include <array>
#include "CharData.h"
#include "text_utils.h"

#include "text_box_scroll.h"


constexpr auto kTilesPerRow = 32;
constexpr auto kTilesPerCol = 24;

TextBoxScroll::TextBoxScroll(const CharData* char_data_src, int bg_idx, u16* bg_map_ptr, u16* bg_tile_ptr){            

    this->bg_map_ptr = bg_map_ptr;
    this->bg_tile_ptr_front = bg_tile_ptr;

    this->char_data = char_data_src;
    
    // Reserve Tilemap copy for a 3x3 block of 8x8 tiles at 4bpp
    tileset_buffer = new u32[3 * 3 * tile_size_in_u32];

    // Deault values for cursor advance
    this->text_format.space_width = 6; 
    this->text_format.kerning = 1; 
    this->text_format.line_advance = 13; 
    this->text_format.margin = 4;
    this->text_format.color = 2; 

    this-> text_cursor.pos_x = 0;
    this-> text_cursor.pos_y = 0;

    this->bg_idx = bg_idx;

    this->current_view = BOX_FRONT;
    this->scroll_offset = 0;

}

TextBoxScroll::~TextBoxScroll(){
    delete[] tileset_buffer;
}



/*
    CANVAS INITIALIZATION
*/

// Writes the tile indices of either the front or back canvas to the tilemap 
// Only uses relative offsets of the bounds struct
u8 TextBoxScroll::write_map(u8 y_off, BoxView view, text_utils::TextBounds bounds){
    const u8 start_val = y_off;
    const u8 end_val = y_off + bounds.y_width();

    // End of Tilemap memory, so it can be wrapped around back to the start
    const u32 total_tiles = text_utils::tiles_per_axis * text_utils::tiles_per_axis;
    // Offset the drawn tiles by either the front or back view 
    const u16 view_offset = view * (bounds.y_width() * bounds.x_width());

    // The 0th tile is reserved for transparency
    u16 tile_idx_acc = 1;
    for(int i = start_val; i < end_val; i++){
        for(int j = bounds.x_start; j < bounds.x_end; j++){
            u32 idx = (i * text_utils::tiles_per_axis + j) % total_tiles;
            bg_map_ptr[idx] = view_offset + tile_idx_acc;
            tile_idx_acc++;
        }
    }
    
    return end_val % text_utils::tiles_per_axis;
}

/*
    Initializes the field in which the data is written to
    places the cursor to the start position
*/
// Size is given in tiles
void TextBoxScroll::init_canvas(u8 y_start, u8 y_end, u8 x_start, u8 x_end){

    // We need to "fake" a start position of the canvas by initializing the canvas at the very top
    // and then scrolling the background down until the top position appears at the desired screen pos
    // The caller of functions always gets this pretend canvas and never gets exposed the full canvas of double the size
    // However they are allowed to flip the "front" and "back" by initiating a scrolling function call   


    // Check if size is negative 
    if((y_start >= y_end) || (x_start >= x_end))
        sassert(0, "Text box size must be positive!");

    // Initialization size is reduced by half to allow for the scrolling window area
    // within a 256px high background
    if((y_start >= kTilesPerCol / 2) || (y_end >= kTilesPerCol / 2) || (x_start >= kTilesPerRow) || (x_end >= kTilesPerRow))
        sassert(0, "Invalid Area. Must fit screen width and within half the screen height!");    

    // Populate the metadata
    text_bounds.y_start = y_start;
    text_bounds.y_end = y_end;
    text_bounds.x_start = x_start;
    text_bounds.x_end = x_end;

    // Assign the tileset offset of the back side
    this->bg_tile_ptr_back = bg_tile_ptr_front + (text_bounds.x_width()) * (text_bounds.y_width()) * tile_size_in_u16;

    clear_tilemap();
    clear_tileset();

    // Initialize the Front to tilemap mapping 
    scroll_offset = write_map(0, BOX_FRONT, text_bounds);

    // Scroll the background to the user defined offset
    bgScroll(bg_idx, 0, y_start * 8);

    // Reset the cursor
    set_cursor_position(text_format.margin, 0);


    // Window bounds are provided as pixel values
    text_utils::TextBounds win_bounds = {
        .y_start = text_bounds.y_start * 8,
        .x_start = text_bounds.x_start * 8,
        .y_end = text_bounds.y_end * 8 / 2,
        .x_end = text_bounds.x_end * 8,
    };    

    // Initialize the bg window
    // Currently hardcoded to window 0
    // The window needs the real screen position ie the "canvas view" set by the user
    // NOTE: For testing, ive disabled the window
    //text_utils::init_window(false, bg_idx, WINDOW_0, win_bounds);

}

// instantly switches between the front and back canvas
void TextBoxScroll::flip_view(){

    BoxView next_view = current_view == BOX_FRONT? BOX_BACK : BOX_FRONT;

    // Override tiles for the next map;
    scroll_offset = write_map(scroll_offset, next_view, text_bounds);

    current_view = next_view;
    bgScroll(bg_idx, 0, text_bounds.y_width() * 8);

}

void TextBoxScroll::clear_view(BoxView view){
    u32 zero_hw = 0;

    // Only clears the passed front or back view of the tilemap
    int clear_size = tile_size_in_u32 * text_bounds.y_width() * text_bounds.x_width();
    u16* clear_ptr = view == BOX_FRONT ? bg_tile_ptr_front : bg_tile_ptr_back; 

    swiCopy(&zero_hw, clear_ptr, clear_size | COPY_MODE_WORD | COPY_MODE_FILL);

}


void TextBoxScroll::clear_current_view(){
    clear_view(current_view);
}

// Clears the tileset entires. Does not perform a reconstruction
// May be called from outside to clear the canvas 
void TextBoxScroll::clear_tileset(){

    // Clear the entire tileset
    u32 zero_hw = 0;
    swiCopy(&zero_hw, bg_tile_ptr_front, (kTilesPerCol * kTilesPerRow * 8) | COPY_MODE_WORD | COPY_MODE_FILL);
}

// Clears the tilemap enties. Does not perform reconstruction
// Should only be called by the initialization and never be used from the outside directly 
void TextBoxScroll::clear_tilemap(){

    // Clear the entire tilemap which is used by the canvas
    // Only to be used on intialization and destruction to make sure the canvas is clean
    u32 zero_hw = 0;
    swiCopy(&zero_hw, this->bg_map_ptr, (kTilesPerCol * kTilesPerRow) | COPY_MODE_WORD | COPY_MODE_FILL);

}


/*
    PRINTING FUNCTIONS
*/

// Accepts internal char idx. Does not know the ASCII representation of the character
void TextBoxScroll::push_char(int idx, bool advance){
    sassert(idx < char_data->char_cnt, "Invalid Char Idx accessed!");

    u16* current_tile_ptr = current_view == BOX_FRONT ? bg_tile_ptr_front : bg_tile_ptr_back;

    text_utils::copy_rows_to_buffer(text_bounds, text_cursor, current_tile_ptr, tileset_buffer);
    text_utils::write_char_to_buffer(text_cursor, tileset_buffer, char_data, idx, text_format.color, 1);
    text_utils::copy_buffer_to_rows_safe(text_bounds, text_cursor, current_tile_ptr, tileset_buffer);

    if(advance){
        u8 idx_stride = char_data->strides[idx] + text_format.kerning;
        // We do a somewhat unnecessary convert here just to convert it back. We might wanna adjust that
        u8 target_stride_x = idx_stride + 8 * text_cursor.tile_x() + text_cursor.stride_x();   
        u8 target_y = 8 * text_cursor.tile_y() + text_cursor.stride_y();
        set_cursor_position(target_stride_x, target_y);
    }
}

void TextBoxScroll::push_ascii_string(const char* text){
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

void TextBoxScroll::set_cursor_position(u8 x, u8 y){

    if(x / 8 >= text_bounds.x_width() || y / 8 >= text_bounds.y_width() )
        sassert(0, "Invalid cursor position!");

    text_cursor.pos_x = x;
    text_cursor.pos_y = y;
}

void TextBoxScroll::set_cursor_crlf(){
    // Perform a bounds check
    // If the start of the character is outside the box
    // then its the lib users fault, and it will be just cut off
    // However we need to secure ourselves so the pointer itself is not outside the canvas
    sassert(text_cursor.pos_y + text_format.line_advance < text_bounds.y_width()* 8, "new line out of box bounds!"); 
    
    u8 new_cursor_x = text_format.margin; 
    u8 new_cursor_y = text_cursor.pos_y + text_format.line_advance; 
    set_cursor_position(new_cursor_x, new_cursor_y);

}

/*
    TEXT CONFIGURATION
*/

void TextBoxScroll::set_text_format(text_utils::TextFormat text_format){
    this->text_format = text_format;
}

void TextBoxScroll::set_font(const CharData* char_data_src){
    this->char_data = char_data_src;
}

void TextBoxScroll::set_color(u8 color){
    this->text_format.color = color;
}

/*
    CANVAS DATA GETTERS
*/

u32 TextBoxScroll::get_rem_pixels_row(){
    int rem_pixels = 0;
    rem_pixels = (text_bounds.x_width() * 8 - text_cursor.pos_x ); 
    return rem_pixels;
}


u32 TextBoxScroll::get_rem_pixels_col(){
    return text_bounds.y_width() * 8 - text_cursor.pos_y;   
}


// Calculates the width in pixels of a given word
// REQUIRES THE WORD TO BE ZERO TERMINATED!
u32 TextBoxScroll::get_word_width_px(const char* word){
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



