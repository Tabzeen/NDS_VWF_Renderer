
#pragma once

#include <optional>
#include "CharData.h"
#include "Font2_bin.h"


namespace Fonts::Font2 {

    std::optional<uint16_t> map_fn(uint16_t in) {
        if(in >= 0x21 && in < 0x21 + 96)
            return in - 0x21;

        return std::nullopt;
    }
    
    constexpr CharData Data = {
        .version        = 512,
        .font_dim       = 16,
        .char_cnt       = 96,
        .char_size_u8   = 32,
        .strides        = Font2_bin + 8,
        .pixels         = Font2_bin + 104,
        .map_fn         = &map_fn
    };

}
