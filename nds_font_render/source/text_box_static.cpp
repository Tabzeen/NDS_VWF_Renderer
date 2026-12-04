
#include <nds.h>
#include <stdio.h> 
#include <string.h>
#include <array>
#include "CharData.h"
#include "text_utils.h"

#include "text_box_static.h"


constexpr auto kTilesPerRow = 32;
constexpr auto kTilesPerCol = 24;

TextBoxStatic::TextBoxStatic(const CharData* char_data_src, u16* bg_map_ptr, u16* bg_tile_ptr){            

    this->bg_map_ptr = bg_map_ptr;
    this->bg_tile_ptr = bg_tile_ptr;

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

}

TextBoxStatic::~TextBoxStatic(){
    delete[] tileset_buffer;
}



/*
    CANVAS INITIALIZATION
*/


/*
    Initializes the field in which the data is written to
    places the cursor to the start position
*/
void TextBoxStatic::init_canvas(u8 y_start, u8 y_end, u8 x_start, u8 x_end){

    if((y_start >= kTilesPerCol) || (y_end >= kTilesPerCol) || (x_start >= kTilesPerRow) || (x_end >= kTilesPerRow))
        sassert(0, "Text area out of tilemap bounds!");    

    if((y_start >= y_end) || (x_start >= x_end))
        sassert(0, "Invalid text area size!");

    // Populate the metadata
    text_bounds.y_start = y_start;
    text_bounds.y_end = y_end;
    text_bounds.x_start = x_start;
    text_bounds.x_end = x_end;

    clear_tilemap();
    clear_tileset();

    u16 tile_idx_acc = 1;
    for(int i = y_start; i < y_end; i++){
        for(int j = x_start; j < x_end; j++){
            *(bg_map_ptr + i * 32 + j) = tile_idx_acc;
            tile_idx_acc++;         
        }
    }

    // Reset the cursor
    set_cursor_position(text_format.margin, 0);

}


// Clears the tileset entires. Does not perform a reconstruction
// May be called from outside to clear the canvas 
void TextBoxStatic::clear_tileset(){

    // Clear the entire tileset
    u32 zero_hw = 0;
    swiCopy(&zero_hw, bg_tile_ptr, (kTilesPerCol * kTilesPerRow * 8) | COPY_MODE_WORD | COPY_MODE_FILL);
}

// Clears the tilemap enties. Does not perform reconstruction
// Should only be called by the initialization and never be used from the outside directly 
void TextBoxStatic::clear_tilemap(){

    // Clear entire tilemap first
    u32 zero_hw = 0;
    swiCopy(&zero_hw, bg_map_ptr, (kTilesPerCol * kTilesPerRow  / 2) | COPY_MODE_WORD | COPY_MODE_FILL);

}


/*
    PRINTING FUNCTIONS
*/

// Accepts internal char idx. Does not know the ASCII representation of the character
void TextBoxStatic::push_char(int idx, bool advance){
    sassert(idx < char_data->char_cnt, "Invalid Char Idx accessed!");

    text_utils::copy_rows_to_buffer(text_bounds, text_cursor, bg_tile_ptr, tileset_buffer);
    text_utils::write_char_to_buffer(text_cursor, tileset_buffer, char_data, idx, text_format.color, 1);
    text_utils::copy_buffer_to_rows(text_bounds, text_cursor, bg_tile_ptr, tileset_buffer);

    if(advance){
        u8 idx_stride = char_data->strides[idx] + text_format.kerning;
        // We do a somewhat unnecessary convert here just to convert it back. We might wanna adjust that
        u8 target_stride_x = idx_stride + 8 * text_cursor.tile_x() + text_cursor.stride_x();   
        u8 target_y = 8 * text_cursor.tile_y() + text_cursor.stride_y();
        set_cursor_position(target_stride_x, target_y);
    }
}

void TextBoxStatic::push_ascii_string(const char* text){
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

void TextBoxStatic::set_cursor_position(u8 x, u8 y){

    if(x / 8 >= text_bounds.x_width() || y / 8 >= text_bounds.y_width() )
        sassert(0, "Invalid cursor position!");

    text_cursor.pos_x = x;
    text_cursor.pos_y = y;
}

void TextBoxStatic::set_cursor_crlf(){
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

void TextBoxStatic::set_text_format(text_utils::TextFormat text_format){
    this->text_format = text_format;
}

void TextBoxStatic::set_font(const CharData* char_data_src){
    this->char_data = char_data_src;
}

void TextBoxStatic::set_color(u8 color){
    this->text_format.color = color;
}

/*
    CANVAS DATA GETTERS
*/

u32 TextBoxStatic::get_rem_pixels_row(){
    int rem_pixels = 0;
    rem_pixels = (text_bounds.x_width() * 8 - text_cursor.pos_x ); 
    return rem_pixels;
}


u32 TextBoxStatic::get_rem_pixels_col(){
    return text_bounds.y_width() * 8 - text_cursor.pos_y;   
}


// Calculates the width in pixels of a given word
// REQUIRES THE WORD TO BE ZERO TERMINATED!
u32 TextBoxStatic::get_word_width_px(const char* word){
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



