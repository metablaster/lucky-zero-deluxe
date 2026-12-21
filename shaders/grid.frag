#version 450

layout(location = 0) in vec4 cell_color;
layout(location = 1) flat in uint cell_flags;
layout(location = 2) flat in int cell_number;
layout(location = 3) flat in vec2 cell_size;
layout(location = 4) in vec2 cell_uv;
layout(location = 0) out vec4 out_color;

// 3x5 digit bitmaps, row-major with the top-left pixel at bit zero.
uint DigitMask(int digit) {
    switch (digit) {
        case 0: return 31599u;
        case 1: return 29850u;
        case 2: return 29671u;
        case 3: return 31207u;
        case 4: return 18925u;
        case 5: return 31183u;
        case 6: return 31695u;
        case 7: return 9383u;
        case 8: return 31727u;
        case 9: return 31215u;
        default: return 0u;
    }
}

bool IsNumberGlyphPixel() {
    int number = max(cell_number, 0);
    int digit_count = cell_number < 0 || number >= 10 ? 2 : 1;
    int column_count = digit_count == 2 ? 7 : 3;
    float glyph_scale = min(3.0, min(cell_size.x / float(column_count), cell_size.y / 5.0));
    if (glyph_scale < 1.0) {
        return false;
    }

    vec2 pixel_position = cell_uv * cell_size;
    float origin_x = (cell_size.x - float(column_count) * glyph_scale) * 0.5;
    float origin_y = (cell_size.y - 5.0 * glyph_scale) * 0.5;
    int column = int(floor((pixel_position.x - origin_x) / glyph_scale));
    int row = int(floor((pixel_position.y - origin_y) / glyph_scale));
    if (row < 0 || row >= 5 || column < 0 || column >= column_count) {
        return false;
    }

    int digit;
    int digit_column;
    if (digit_count == 1) {
        digit = number;
        digit_column = column;
    } else if (cell_number < 0) {
        digit = 0;
        if (column == 3) {
            return false;
        }
        digit_column = column < 3 ? column : column - 4;
    } else if (column < 3) {
        digit = number / 10;
        digit_column = column;
    } else if (column > 3) {
        digit = number % 10;
        digit_column = column - 4;
    } else {
        return false;
    }

    uint bit = 1u << uint(row * 3 + digit_column);
    return (DigitMask(digit) & bit) != 0u;
}

void main() {
    out_color = cell_color;

    if ((cell_flags & 2u) != 0u) {
        out_color.rgb = mix(out_color.rgb, vec3(1.0, 0.85, 0.1), 0.65);
    } else if ((cell_flags & 1u) != 0u) {
        out_color.rgb = mix(out_color.rgb, vec3(1.0), 0.2);
    }

    if (IsNumberGlyphPixel()) {
        out_color = vec4(1.0);
    }
}
