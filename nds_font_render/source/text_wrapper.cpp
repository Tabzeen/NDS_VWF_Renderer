#include <nds.h>
#include <stdio.h> 
#include <string.h>
#include "CharData.h"

#include "text_wrapper.h"


TextWrapper::TextWrapper(TextEngine* text_engine){
    this->text_engine = text_engine;
};

TextWrapper::~TextWrapper(){

};

bool TextWrapper::word_fits_row(char* word){
    return text_engine->get_rem_pixels_row() >= text_engine->get_word_width_px(word);  
};

void TextWrapper::print_text(char* text){
    char* word_buffer [32] = {}; 
    u8 word_width = 0;
    u8 memory_offset = 0;



    sassert()
}

