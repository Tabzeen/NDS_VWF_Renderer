#pragma once

#include <nds.h>
#include <array>
#include <cstdint>
#include "CharData.h"
#include "text_box_static.h"


class TextWrapper{
public:

    TextWrapper(TextBoxScroll* text_engine);
    ~TextWrapper();
    void print_text(char* word); 


private:

    TextBoxScroll* text_engine;
    char* word_buffer[32];
    bool word_fits_row(char* word);

};