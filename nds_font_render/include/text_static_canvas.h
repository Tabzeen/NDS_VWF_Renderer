#pragma once

#include <nds.h>
#include "CharData.h"
#include "text_utils.h"
#include "text_box.h"

class TextStaticCanvas {

public:
    TextStaticCanvas(CharData* font, text_utils::TextFormat format, int bg_idx);
    ~TextStaticCanvas();

        

private:

    TextBox text_box;

};