#pragma once

// Window-message IDs, control IDs and UI constants.

#include "Common.h"

inline constexpr UINT WM_STOCKFISH_MOVE = WM_APP + 100;

inline constexpr UINT WM_UCI_LOG_UPDATED = WM_APP + 101;

inline constexpr UINT WM_ANALYSIS_DONE = WM_APP + 102;

inline constexpr UINT WM_REMOTE_HTTP = WM_APP + 103;

inline constexpr UINT WM_DEFER_ENGINE_START = WM_APP + 104;

inline constexpr UINT WM_STARTUP_ENGINE_READY = WM_APP + 107;

inline constexpr UINT WM_STARTUP_ENGINE_DONE = WM_APP + 108;

inline constexpr UINT WM_STARTUP_SLOT_READY = WM_APP + 109;

inline constexpr UINT WM_PLAY_ENGINE_IDLE = WM_APP + 110;

inline constexpr UINT WM_PUZZLE_READY = WM_APP + 111;

inline constexpr int ID_ELO_EDIT = 1001;

inline constexpr int ID_MAX_STRENGTH_CHECK = 1002;

inline constexpr int ID_DEPTH_EDIT = 1003;

inline constexpr int ID_PLAY_WHITE_RADIO = 1004;

inline constexpr int ID_PLAY_BLACK_RADIO = 1005;

inline constexpr int ID_LOAD_PGN_BUTTON = 1006;

inline constexpr int ID_COPY_PGN_BUTTON = 1007;

inline constexpr int ID_SAVE_PGN_BUTTON = 1008;

inline constexpr int ID_PREV_MOVE_BUTTON = 1009;

inline constexpr int ID_NEXT_MOVE_BUTTON = 1010;

inline constexpr int ID_FIRST_MOVE_BUTTON = 1024;

inline constexpr int ID_LAST_MOVE_BUTTON = 1025;

inline constexpr int ID_PASTE_PGN_BUTTON = 1014;

inline constexpr int ID_PRIMARY_ENGINE_COMBO = 1015;

inline constexpr int ID_SECONDARY_ENGINE_COMBO = 1016;

inline constexpr int ID_SECONDARY_ELO_EDIT = 1017;

inline constexpr int ID_SECONDARY_MAX_STRENGTH_CHECK = 1018;

inline constexpr int ID_SECONDARY_DEPTH_EDIT = 1019;

inline constexpr int ID_SECONDARY_USE_ANALYSIS_CHECK = 1020;

inline constexpr int ID_EVALUATE_MOVES_CHECK = 1023;

inline constexpr int ID_SWAP_ENGINE_SIDES_BUTTON = 1026;

inline constexpr int ID_SOUND_TOGGLE_BUTTON = 1027;

inline constexpr int ID_LINES_COUNT_EDIT = 1028;

inline constexpr int ID_FULL_CONTINUOUS_ANALYSIS_CHECK = 1029;

inline constexpr int ID_REMOTE_EVAL_CHECK = 1031;

inline constexpr int ID_REMOTE_PLAY_AS_ENGINE_CHECK = 1032;

inline constexpr int ID_ENGINE_TIMEOUT_EDIT = 1033;

inline constexpr int ID_ENGINE_THREADS_EDIT = 1037;

inline constexpr int ID_CLOCK_EDIT = 1047;

inline constexpr int ID_TIME_PERCENT_EDIT = 1086;

inline constexpr int ID_FIXED_DEPTH_ANALYSIS_CHECK = 1048;

inline constexpr int ID_HINTS_CHECK = 1090;

inline constexpr int ID_DRAW_REPETITION_CHECK = 1091;

inline constexpr int ID_DRAW_FIFTY_MOVES_CHECK = 1092;

inline constexpr int ID_DRAW_MATERIAL_CHECK = 1093;

inline constexpr int ID_PAUSE_ENGINES_BUTTON = 1094;

inline constexpr int ID_HUMAN_MOVE_CHECK = 1049;

inline constexpr int ID_HUMAN_ELO_EDIT = 1050;

inline constexpr int ID_HUMAN_TIME_CHECK = 1051;

inline constexpr int ID_HUMAN_DEPTH_OFFSET_EDIT = 1052;

inline constexpr int ID_INSTANT_REPLY_CHECK = 1055;

inline constexpr int ID_RANDOMIZE_LINES_CHECK = 1056;

inline constexpr int ID_MOVE_DELAY_EDIT = 1059;

inline constexpr int ID_EXPORT_GIF_BUTTON = 1060;

inline constexpr int ID_LOAD_GIF_BUTTON = 1061;

inline constexpr int ID_EXPORT_MP4_BUTTON = 1062;

inline constexpr int ID_BOARD_CONFIG_MOVE_EDIT = 1064;

inline constexpr int ID_BOARD_CONFIG_APPLY_BUTTON = 1065;

inline constexpr int ID_BOARD_VARIANT_STANDARD_RADIO = 1066;

inline constexpr int ID_BOARD_VARIANT_FOG_RADIO = 1067;

inline constexpr int ID_BOARD_VARIANT_CHECKERS_RADIO = 1068;

inline constexpr int ID_PIECE_ANIMATIONS_CHECK = 1069;

inline constexpr int ID_SMOOTH_EVAL_CHECK = 1070;

inline constexpr int ID_FORCE_JUMP_CHECK = 1071;

inline constexpr int ID_MAJORITY_CHECK = 1072;

inline constexpr int ID_SAVE_POSITION_BUTTON = 1073;

inline constexpr int ID_BOARD_VARIANT_COMPLEX_CHECKERS_RADIO = 1074;

inline constexpr int ID_BOARD_CONFIG_WHITE_NAME_EDIT = 1075;

inline constexpr int ID_BOARD_CONFIG_BLACK_NAME_EDIT = 1076;

inline constexpr int ID_EXPORT_THREADS_EDIT = 1077;

inline constexpr int ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE = 2000;

inline constexpr int ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE = 2100;

inline constexpr int ID_PRIMARY_CUSTOM_OPTION_CHECK_BASE = 2200;

inline constexpr int ID_SECONDARY_CUSTOM_OPTION_CHECK_BASE = 2300;

inline constexpr int ID_PRIMARY_CUSTOM_OPTION_BUTTON_BASE = 2400;

inline constexpr int ID_SECONDARY_CUSTOM_OPTION_BUTTON_BASE = 2500;

inline constexpr int kHumanTimeBucketMultiplierCount = 5;

inline constexpr int kHumanTimeSkipCheckCount = 7;

inline constexpr int kHumanTimeThresholdEditCount = 4;

inline constexpr int kInstantReplyConditionCount = 5;

inline constexpr int ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE = 1300;

inline constexpr int ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE = 1310;

inline constexpr int ID_HUMAN_TIME_THRESHOLD_EDIT_BASE = 1320;

inline constexpr int ID_HUMAN_TIME_SKIP_CHECK_BASE = 1340;

inline constexpr int ID_INSTANT_REPLY_CONDITION_CHECK_BASE = 1360;

inline constexpr int kGifExportSettingEditCount = 7;

inline constexpr int ID_GIF_EXPORT_SETTING_EDIT_BASE = 1380;


inline constexpr int ID_GIF_EXPORT_SHOW_LINES_CHECK = 1392;

inline constexpr int ID_GIF_EXPORT_EMBED_PGN_CHECK = 1393;

inline constexpr int ID_GIF_EXPORT_SHOW_ELO_ACCURACY_CHECK = 1394;

inline constexpr int ID_GIF_EXPORT_SHOW_BRILLIANT_PATHWAY_CHECK = 1395;

inline constexpr int ID_GIF_EXPORT_PIECE_ANIMATIONS_CHECK = 1396;

inline constexpr int ID_GIF_EXPORT_SMOOTH_EVAL_CHECK = 1397;

inline constexpr int kMp4ExportSettingEditCount = 16;

inline constexpr int ID_MP4_EXPORT_SETTING_EDIT_BASE = 1420;


inline constexpr int ID_MP4_EXPORT_SHOW_LINES_CHECK = 1442;

inline constexpr int ID_MP4_EXPORT_EMBED_PGN_CHECK = 1443;

inline constexpr int ID_MP4_EXPORT_SHOW_ELO_ACCURACY_CHECK = 1444;

inline constexpr int ID_MP4_EXPORT_SHOW_EVAL_BAR_CHECK = 1445;

inline constexpr int ID_MP4_EXPORT_SHOW_EVAL_GRAPH_CHECK = 1446;

inline constexpr int ID_MP4_EXPORT_SHOW_MOVE_LIST_CHECK = 1447;

inline constexpr int ID_MP4_EXPORT_SHOW_QUALITY_SUMMARY_CHECK = 1448;

inline constexpr int ID_MP4_EXPORT_SHOW_ARROWS_CHECK = 1449;

inline constexpr int ID_MP4_EXPORT_SHOW_BRILLIANT_PATHWAY_CHECK = 1450;

inline constexpr int ID_MP4_EXPORT_INCLUDE_AUDIO_CHECK = 1451;

inline constexpr int ID_MP4_EXPORT_YOUTUBE_SHORTS_CHECK = 1452;

inline constexpr int ID_MP4_EXPORT_PIECE_ANIMATIONS_CHECK = 1453;

inline constexpr int ID_MP4_EXPORT_SMOOTH_EVAL_CHECK = 1454;

inline constexpr int ID_MP4_EXPORT_SHOW_WINNER_CHECK = 1455;

inline constexpr int ID_MP4_EXPORT_FIND_MOVE_CHECK = 1456;

inline constexpr int ID_MP4_EXPORT_INTRO_CHECK = 1457;

inline constexpr int kMaxCustomOptionInputs = 64;

inline constexpr DWORD kUciEngineLoadTimeoutMs = 15000;

inline constexpr int ID_EDIT_EMPTY = 1200;

inline constexpr int ID_EDIT_WHITE_KING = 1201;

inline constexpr int ID_EDIT_WHITE_QUEEN = 1202;

inline constexpr int ID_EDIT_WHITE_ROOK = 1203;

inline constexpr int ID_EDIT_WHITE_BISHOP = 1204;

inline constexpr int ID_EDIT_WHITE_KNIGHT = 1205;

inline constexpr int ID_EDIT_WHITE_PAWN = 1206;

inline constexpr int ID_EDIT_BLACK_KING = 1211;

inline constexpr int ID_EDIT_BLACK_QUEEN = 1212;

inline constexpr int ID_EDIT_BLACK_ROOK = 1213;

inline constexpr int ID_EDIT_BLACK_BISHOP = 1214;

inline constexpr int ID_EDIT_BLACK_KNIGHT = 1215;

inline constexpr int ID_EDIT_BLACK_PAWN = 1216;

inline constexpr int ID_EDIT_CLEAR_BOARD = 1217;
