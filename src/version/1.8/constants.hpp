#pragma once

#define READABLE_GAME_VERSION "1.8"
#define READABLE_GAME_VERSION_FULL "1.811"
#define OBJECT_LIMIT 11999
#define LAST_MAIN_LEVEL_ID 16

enum class PCommandType
{
    XVelocity,
    Gravity,
    YStart
};

// block tab
#define BLOCK_TAB \
"square_01_001.png", \
"square_02_001.png", \
"square_03_001.png", \
"square_04_001.png", \
"square_05_001.png", \
"square_06_001.png", \
"square_07_001.png", \
"square_08_001.png", \
"square_c_01_001.png", \
"square_c_02_001.png", \
"square_c_03_001.png", \
"square_c_04_001.png", \
"square_c_05_001.png", \
"square_c_06_001.png", \
"square_c_07_001.png", \
"square_d_01_001.png", \
"square_d_02_001.png", \
"square_d_03_001.png", \
"square_d_05_001.png", \
"square_d_06_001.png", \
"square_d_07_001.png", \
"square_e_01_001.png", \
"square_e_02_001.png", \
"square_e_03_001.png", \
"square_e_04_001.png", \
"square_e_05_001.png", \
"square_e_06_001.png", \
"square_e_07_001.png", \
"square_f_01_001.png", \
"square_f_02_001.png", \
"square_f_03_001.png", \
"square_f_04_001.png", \
"square_f_05_001.png", \
"square_f_06_001.png", \
"square_f_07_001.png", \
"square_g_01_001.png", \
"square_g_02_001.png", \
"square_g_03_001.png", \
"square_g_04_001.png", \
"square_g_05_001.png", \
"square_g_06_001.png", \
"square_g_07_001.png", \
"square_g_08_001.png", \
"square_g_09_001.png", \
"square_g_10_001.png", \
"square_g_11_001.png", \
"lightsquare_01_01_001.png", \
"lightsquare_01_02_001.png", \
"lightsquare_01_03_001.png", \
"lightsquare_01_04_001.png", \
"lightsquare_01_05_001.png", \
"lightsquare_01_06_001.png", \
"lightsquare_01_07_001.png", \
"lightsquare_02_01_001.png", \
"lightsquare_02_02_001.png", \
"lightsquare_02_03_001.png", \
"lightsquare_02_04_001.png", \
"lightsquare_02_05_001.png", \
"lightsquare_02_06_001.png", \
"lightsquare_02_07_001.png", \
"lightsquare_02_08_001.png", \
"lightsquare_03_01_001.png", \
"lightsquare_03_02_001.png", \
"lightsquare_03_03_001.png", \
"lightsquare_03_04_001.png", \
"lightsquare_03_05_001.png", \
"lightsquare_03_06_001.png", \
"lightsquare_03_07_001.png", \
"lightsquare_04_01_001.png", \
"lightsquare_04_02_001.png", \
"lightsquare_04_03_001.png", \
"lightsquare_04_05_001.png", \
"lightsquare_04_06_001.png", \
"lightsquare_04_07_001.png", \
"block001_01_001.png", \
"block001_02_001.png", \
"block001_03_001.png", \
"block001_04_001.png", \
"block001_05_001.png", \
"block001_06_001.png", \
"block001_07_001.png", \
"block002_01_001.png", \
"block002_02_001.png", \
"block002_03_001.png", \
"block002_04_001.png", \
"block002_05_001.png", \
"block002_06_001.png", \
"block002_07_001.png"

// block tab (unlisted)
#define BLOCK_TAB_UNLISTED \
"square_j_01_001.png", \
"square_j_02_001.png", \
"square_j_03_001.png", \
"square_j_04_001.png", \
"square_j_05_001.png", \
"square_j_06_001.png", \
"square_j_07_001.png", \
"square_j_08_001.png", \
"square_j_09_001.png"

// slab tab (it rhymes!)
#define SLAB_TAB \
"plank_01_001.png", \
"plank_01_02_001.png", \
"plank_01_03_001.png", \
"square_01_small_001.png", \
"plank_01_small_001.png", \
"colorPlank_01_001.png", \
"colorSquare_01_small_001.png", \
"colorPlank_01_small_001.png", \
"invis_square_01_001.png", \
"invis_plank_01_001.png", \
"invis_square_01_small_001.png", \
"invis_plank_01_small_001.png", \
"square_b_01_001.png", \
"square_b_05_001.png", \
"square_b_04_001.png", \
"square_b_06_001.png", \
"square_b_02_001.png", \
"square_b_03_001.png", \
"square_h_01_001.png", \
"square_h_02_001.png", \
"square_h_03_001.png", \
"square_h_04_001.png", \
"square_h_05_001.png", \
"square_h_06_001.png", \
"square_h_07_001.png", \
"square_h_08_001.png", \
"square_h_09_001.png", \
"square_h_10_001.png", \
"brick_02_001.png"

#define SLAB_TAB_UNLISTED \
"plank_j_01_001.png", \
"plank_j_02_001.png"

#define LAYOUT_TAB \
"blockOutline_01_001.png", \
"blockOutline_02_001.png", \
"blockOutline_03_001.png", \
"blockOutline_04_001.png", \
"blockOutline_05_001.png", \
"blockOutline_06_001.png", \
"blockOutline_07_001.png", \
"blockOutline_08_001.png", \
"blockOutline_09_001.png"

#define SLOPE_TAB \
"triangle_a_02_001.png", \
"triangle_a_04_001.png", \
"triangle_c_02_001.png", \
"triangle_c_04_001.png", \
"triangle_d_02_001.png", \
"triangle_d_04_001.png", \
"triangle_e_02_001.png", \
"triangle_e_04_001.png", \
"triangle_f_02_001.png", \
"triangle_f_04_001.png", \
"triangle_g_02_001.png", \
"triangle_g_04_001.png", \
"triangle_g_square_01_001.png", \
"triangle_g_square_02_001.png", \
"triangle_g_square_03_001.png", \
"triangle_b_01_001.png", \
"triangle_b_02_001.png", \
"triangle_b_square_01_001.png", \
"triangle_b_square_02_001.png", \
"triangle_h_01_001.png", \
"triangle_h_02_001.png", \
"triangle_h_square_01_001.png", \
"triangle_h_square_02_001.png", \
"lighttriangle_01_02_001.png", \
"lighttriangle_01_04_001.png", \
"lighttriangle_02_02_001.png", \
"lighttriangle_02_04_001.png", \
"lighttriangle_03_02_001.png", \
"lighttriangle_03_04_001.png", \
"lighttriangle_04_02_001.png", \
"lighttriangle_04_04_001.png", \
"lighttriangle_05_02_001.png", \
"lighttriangle_05_04_001.png", \
"block001_slope_01_001.png", \
"block001_slope_02_001.png", \
"block002_slope_01_001.png", \
"block002_slope_02_001.png"

#define SLOPE_TAB_UNLISTED \
"plank_01_slope_01_001.png", \
"plank_01_slope_02_001.png", \
"plank_01_square_01_001.png", \
"plank_01_square_02_001.png", \
"plank_j_slope_02_001.png", \
"plank_j_slope_04_001.png", \
"plank_j_slope_square_01_001.png", \
"plank_j_slope_square_02_001.png", \
"plank_j_slope_square_03_001.png"

// spike tab
#define SPIKE_TAB \
"spike_01_001.png", \
"spike_02_001.png", \
"spike_03_001.png", \
"spike_04_001.png", \
"colorSpike_01_001.png", \
"colorSpike_02_001.png", \
"colorSpike_03_001.png", \
"colorSpike_04_001.png", \
"invis_spike_01_001.png", \
"invis_spike_02_001.png", \
"invis_spike_03_001.png", \
"invis_spike_04_001.png", \
"iceSpike_01_001.png", \
"iceSpike_02_001.png", \
"iceSpike_03_001.png", \
"fakeSpike_01_001.png", \
"fakeSpike_02_001.png", \
"fakeSpike_03_001.png", \
"pit_01_001.png", \
"pit_04_001.png", \
"pit_b_01_001.png", \
"pit_01_slope_01_001.png", \
"pit_01_slope_02_001.png", \
"pit_01_low_001.png", \
"pit_04_slope_01_001.png", \
"pit_04_slope_02_001.png", \
"pit_04_low_001.png", \
"pit_06_001.png", \
"pit_06_2_001.png"

#define SPIKE_TAB_UNLISTED \
"pit_05_001.png", \
"pit_05_02_001.png", \

// orb / pad / portal tab
#define PORTAL_TAB \
"bump_01_001.png", \
"bump_03_001.png", \
"gravbump_01_001.png", \
"ring_01_001.png", \
"ring_03_001.png", \
"gravring_01_001.png", \
"portal_01_front_001.png", \
"portal_02_front_001.png", \
"portal_03_front_001.png", \
"portal_04_front_001.png", \
"portal_07_front_001.png", \
"portal_10_front_001.png", \
"portal_05_front_001.png", \
"portal_06_front_001.png", \
"portal_08_front_001.png", \
"portal_09_front_001.png", \
"portal_11_front_001.png", \
"portal_12_front_001.png", \
"boost_01_001.png", \
"boost_02_001.png", \
"boost_03_001.png", \
"boost_04_001.png"

// orb / pad / portal tab (unlisted)
#define PORTAL_TAB_UNLISTED \
"portal_10_back_001.png"

// ground deco tab
#define GROUND_DECO_TAB \
"d_spikes_01_001.png", \
"d_spikes_02_001.png", \
"d_spikes_03_001.png", \
"d_spikes_04_001.png", \
"d_cloud_01_001.png", \
"d_cloud_02_001.png", \
"d_brick_01_001.png", \
"d_brick_02_001.png", \
"d_brick_03_001.png", \
"d_wave_01_001.png", \
"d_wave_02_001.png", \
"d_wave_03_001.png", \
"d_bar_01_001.png", \
"d_bar_02_001.png", \
"d_bar_07_001.png", \
"d_pit06wave_01_001.png", \
"d_pit06wave_02_001.png", \
"d_pillar_01_001.png", \
"d_pillar_02_001.png", \
"d_pillar_03_001.png", \
"d_gradient_01_001.png", \
"d_gradient_02_001.png", \
"d_gradient_03_001.png"

#define GROUND_DECO_TAB_UNLISTED \
"d_spikeWave_01_001.png", \
"d_spikeWave_02_001.png", \
"d_grass_01_001.png", \
"d_grass_02_001.png", \
"d_grass_03_001.png"

// trigger tab
#define TRIGGER_TAB \
"edit_eTintBGBtn_001.png", \
"edit_eTintGBtn_001.png", \
"edit_eTintLBtn_001.png", \
"edit_eTintObjBtn_001.png", \
"edit_eTintColObjBtn_001.png", \
"edit_eStartPosBtn_001.png", \
"edit_eGhostDBtn_001.png", \
"edit_eGhostEBtn_001.png", \
"sep", \
"edit_eeNoneBtn_001.png", \
"edit_eeFTBtn_001.png", \
"edit_eeFBBtn_001.png", \
"edit_eeFLBtn_001.png", \
"edit_eeFRBtn_001.png", \
"edit_eeSUBtn_001.png", \
"edit_eeSDBtn_001.png", \
"edit_eeFALBtn_001.png", \
"edit_eeFARBtn_001.png", \
"edit_eeFRHBtn_001.png", \
"edit_eeFRHInvBtn_001.png"

// trigger tab (unlisted)
#define TRIGGER_TAB_UNLISTED \
"edit_eeFABtn_001.png", \
"edit_eLevelEndBtn_001.png", \
"edit_eBGEOff_001.png", \
"edit_eBGEOn_001.png"

