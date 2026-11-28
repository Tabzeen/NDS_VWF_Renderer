#pragma once

#include <nds.h>
#include <array>
#include <cstdint>
#include "CharData.h"
#include "text_engine.h"


class TextWrapper{
public:

    TextWrapper(TextEngine* text_engine);
    ~TextWrapper();
    void print_text(char* word); 


private:

    TextEngine* text_engine;
    char* word_buffer[32];
    bool word_fits_row(char* word);

};