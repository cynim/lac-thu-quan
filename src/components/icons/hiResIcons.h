#pragma once

#include <GfxRenderer.h>

#if CROSSPOINT_HIRES_UI_ICONS

// Hi-res artwork for the UI icons, for GfxRenderer::setHiResIcons: each icon
// drawn from the same Lucide SVG at three times its 1x size, which is twice
// its drawn size on a board with a 1.5x UI scale. An icon with no row here is
// drawn by enlarging its 1x bitmap.
//
// The *2x.h and *_96.h headers are CrossPoint's, as it ships them. The
// renderer matches an icon to a row by its size and bytes, so a row only works
// where CrossInk's 1x bitmap is the one CrossPoint made the artwork for. The
// rows below are those: every other CrossInk icon (and every Tabler one) has
// no hi-res artwork yet. CrossPoint's artwork with no CrossInk icon is left
// out (its other *_96.h headers and headerIcons2x.h) or unreferenced (the
// rest of the *2x.h arrays).
//
// To cover more icons, generate their artwork with the command in the icon's
// .manifest, using three times its --sizes (24,32 becomes 72,96), and add the
// rows. cover_96.h comes from scripts/convert_icon.py with a 96 px PNG of
// book-open-filled.svg (kept in this folder) on a white background.

#include "cover.h"
#include "cover_96.h"
#include "dashboardIcons.h"
#include "libraryIcons.h"
#include "listIcons.h"
#include "listIcons2x.h"
#include "moreIcons_72.h"
#include "moreIcons_96.h"
#include "navIcons.h"
#include "opdsIcons2x.h"
#include "readerToolbarIcons2x.h"

static const GfxRenderer::HiResIcon kHiResIcons[] = {
    {CoverIcon, Cover_96Icon, 32, 96},
    {icon_folder_24_bits, icon_folder_72_bits, 24, 72},
    {icon_folder_32_bits, icon_folder_96_bits, 32, 96},
    {icon_file_text_24_bits, icon_file_text_72_bits, 24, 72},
    {icon_file_text_32_bits, icon_file_text_96_bits, 32, 96},
    {icon_image_24_bits, icon_image_72_bits, 24, 72},
    {icon_image_32_bits, icon_image_96_bits, 32, 96},
    {icon_book_24_bits, icon_book_72_bits, 24, 72},
    {icon_book_32_bits, icon_book_96_bits, 32, 96},
    {icon_file_24_bits, icon_file_72_bits, 24, 72},
    {icon_file_32_bits, icon_file_96_bits, 32, 96},
    {icon_wifi_24_bits, icon_wifi_72_bits, 24, 72},
    {icon_wifi_32_bits, icon_wifi_96_bits, 32, 96},
    {icon_radio_tower_24_bits, icon_radio_tower_72_bits, 24, 72},
    {icon_radio_tower_32_bits, icon_radio_tower_96_bits, 32, 96},
    {icon_bookmark_24_bits, icon_bookmark_72_bits, 24, 72},
    {icon_bookmark_32_bits, icon_bookmark_96_bits, 32, 96},
    {icon_usb_24_bits, icon_usb_72_bits, 24, 72},
    {icon_usb_32_bits, icon_usb_96_bits, 32, 96},
    {icon_book_open_24_bits, icon_book_open_72_bits, 24, 72},
    {icon_book_open_32_bits, icon_book_open_96_bits, 32, 96},
    {icon_trash_2_24_bits, icon_trash_2_72_bits, 24, 72},
    {icon_trash_2_32_bits, icon_trash_2_96_bits, 32, 96},
    // libraryIcons.h has refresh-cw at 32 px only.
    {icon_refresh_cw_32_bits, icon_refresh_cw_96_bits, 32, 96},
    // The same Lucide icons under CrossPoint's names: chevrons-left and
    // chevrons-right (its page-first / page-last), menu (its reader-contents)
    // and ellipsis (its reader-more, 24 px only).
    {icon_arrows_left_24_bits, icon_page_first_72_bits, 24, 72},
    {icon_arrows_left_32_bits, icon_page_first_96_bits, 32, 96},
    {icon_arrows_right_24_bits, icon_page_last_72_bits, 24, 72},
    {icon_arrows_right_32_bits, icon_page_last_96_bits, 32, 96},
    {icon_menu_24_bits, icon_reader_contents_72_bits, 24, 72},
    {icon_ellipsis_24_bits, icon_reader_more_72_bits, 24, 72},
    // Lac Thu Quan: the rest of the list, Library, dashboard and hint icons.
    {icon_book_check_24_bits, icon_book_check_72_bits, 24, 72},
    {icon_book_marked_24_bits, icon_book_marked_72_bits, 24, 72},
    {icon_lyra_library_24_bits, icon_lyra_library_72_bits, 24, 72},
    {icon_landmark_24_bits, icon_landmark_72_bits, 24, 72},
    {icon_history_24_bits, icon_history_72_bits, 24, 72},
    {icon_lyra_settings_24_bits, icon_lyra_settings_72_bits, 24, 72},
    {icon_cog_24_bits, icon_cog_72_bits, 24, 72},
    {icon_case_sensitive_24_bits, icon_case_sensitive_72_bits, 24, 72},
    {icon_text_align_start_24_bits, icon_text_align_start_72_bits, 24, 72},
    {icon_transfer_24_bits, icon_transfer_72_bits, 24, 72},
    {icon_lyra_transfer_24_bits, icon_lyra_transfer_72_bits, 24, 72},
    {icon_chevrons_left_right_ellipsis_24_bits, icon_chevrons_left_right_ellipsis_72_bits, 24, 72},
    {icon_home_24_bits, icon_home_72_bits, 24, 72},
    {icon_search_24_bits, icon_search_72_bits, 24, 72},
    {icon_chevron_up_24_bits, icon_chevron_up_72_bits, 24, 72},
    {icon_chevron_down_24_bits, icon_chevron_down_72_bits, 24, 72},
    {icon_arrow_up_24_bits, icon_arrow_up_72_bits, 24, 72},
    {icon_arrow_down_24_bits, icon_arrow_down_72_bits, 24, 72},
    {icon_sliders_horizontal_24_bits, icon_sliders_horizontal_72_bits, 24, 72},
    {icon_arrows_up_24_bits, icon_arrows_up_72_bits, 24, 72},
    {icon_arrows_down_24_bits, icon_arrows_down_72_bits, 24, 72},
    {icon_puzzle_24_bits, icon_puzzle_72_bits, 24, 72},
    {icon_nav_sign_in_24_bits, icon_nav_sign_in_72_bits, 24, 72},
    {icon_nav_update_24_bits, icon_nav_update_72_bits, 24, 72},
    {icon_nav_library_24_bits, icon_nav_library_72_bits, 24, 72},
    {icon_book_check_32_bits, icon_book_check_96_bits, 32, 96},
    {icon_book_marked_32_bits, icon_book_marked_96_bits, 32, 96},
    {icon_lyra_library_32_bits, icon_lyra_library_96_bits, 32, 96},
    {icon_landmark_32_bits, icon_landmark_96_bits, 32, 96},
    {icon_history_32_bits, icon_history_96_bits, 32, 96},
    {icon_lyra_settings_32_bits, icon_lyra_settings_96_bits, 32, 96},
    {icon_cog_32_bits, icon_cog_96_bits, 32, 96},
    {icon_case_sensitive_32_bits, icon_case_sensitive_96_bits, 32, 96},
    {icon_text_align_start_32_bits, icon_text_align_start_96_bits, 32, 96},
    {icon_ellipsis_32_bits, icon_ellipsis_96_bits, 32, 96},
    {icon_transfer_32_bits, icon_transfer_96_bits, 32, 96},
    {icon_lyra_transfer_32_bits, icon_lyra_transfer_96_bits, 32, 96},
    {icon_chevrons_left_right_ellipsis_32_bits, icon_chevrons_left_right_ellipsis_96_bits, 32, 96},
    {icon_menu_32_bits, icon_menu_96_bits, 32, 96},
    {icon_home_32_bits, icon_home_96_bits, 32, 96},
    {icon_search_32_bits, icon_search_96_bits, 32, 96},
    {icon_chevron_up_32_bits, icon_chevron_up_96_bits, 32, 96},
    {icon_chevron_down_32_bits, icon_chevron_down_96_bits, 32, 96},
    {icon_arrow_up_32_bits, icon_arrow_up_96_bits, 32, 96},
    {icon_arrow_down_32_bits, icon_arrow_down_96_bits, 32, 96},
    {icon_sliders_horizontal_32_bits, icon_sliders_horizontal_96_bits, 32, 96},
    {icon_arrows_up_32_bits, icon_arrows_up_96_bits, 32, 96},
    {icon_arrows_down_32_bits, icon_arrows_down_96_bits, 32, 96},
    {icon_puzzle_32_bits, icon_puzzle_96_bits, 32, 96},
    {icon_arrow_down_wide_narrow_32_bits, icon_arrow_down_wide_narrow_96_bits, 32, 96},
    {icon_arrow_up_narrow_wide_32_bits, icon_arrow_up_narrow_wide_96_bits, 32, 96},
    {icon_ellipsis_vertical_32_bits, icon_ellipsis_vertical_96_bits, 32, 96},
    {icon_dash_flame_32_bits, icon_dash_flame_96_bits, 32, 96},
    {icon_dash_finished_32_bits, icon_dash_finished_96_bits, 32, 96},
    {icon_dash_books_32_bits, icon_dash_books_96_bits, 32, 96},
    {icon_dash_total_32_bits, icon_dash_total_96_bits, 32, 96},
    {icon_dash_light_32_bits, icon_dash_light_96_bits, 32, 96},
    {icon_dash_pages_32_bits, icon_dash_pages_96_bits, 32, 96},
    {icon_dash_network_32_bits, icon_dash_network_96_bits, 32, 96},
    {icon_dash_battery_32_bits, icon_dash_battery_96_bits, 32, 96},
    {icon_dash_card_32_bits, icon_dash_card_96_bits, 32, 96},
};

#endif  // CROSSPOINT_HIRES_UI_ICONS
