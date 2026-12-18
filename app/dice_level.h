/* SPDX-License-Identifier: GPL-3.0-only
 * Soft Wax: DICE's loudness model (dice.c): a stab's level in dB = DC_W . dc_features(); the trim brings it to
 * DC_TARGET, the power-on sound's. Made by tools/fit_dice_level.py from 1500 rolls (375 held back: error
 * 1.8 dB, 95 % within 3.6 dB): don't edit by hand. */
#define DC_NF 50
#define DC_TARGET -22.350f
static const float DC_W[DC_NF] = {
    -35.3009f, -33.8832f, -39.6951f, -35.7045f, -49.1596f, -35.6319f,
    -6.5322f, 0.0490002f, 1.24843f, 0.597121f, -1.27577f, -0.131986f,
    0.0844643f, 0.168536f, 1.32934f, 2.48613f, 2.48419f, 0.848312f,
    1.75917f, -0.00509983f, 0.121529f, -0.0294814f, -0.168813f, -2.36979f,
    4.39695f, 1.40356f, 0.920879f, -0.669457f, 0.206133f, 0.0172442f,
    -3.13531f, 1.63489f, 1.15863f, 0.120876f, 0.171805f, 0.0624046f,
    0.115135f, 0.0285436f, -0.502426f, 5.60774f, 12.035f, 0.283559f,
    -0.000128193f, -2.64145f, -0.207233f, -0.528109f, -0.219128f, -0.00376599f,
    -0.00464485f, -0.525594f};
