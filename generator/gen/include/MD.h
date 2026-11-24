
#pragma once

#include <optional>
#include "CharData.h"
#include "MD_bin.h"


namespace Fonts::MD {

    std::optional<uint16_t> map_fn(uint16_t in) {
        // Describe the decoding function here
        return 0;
    }
    
    constexpr CharData Data = {
        .version        = 512,
        .font_dim       = 16,
        .char_cnt       = 96,
        .char_size_u8   = 32,
        .strides        = MD_bin + 8,
        .pixels         = MD_bin + 104,
        .map_fn         = &map_fn
    };

}
