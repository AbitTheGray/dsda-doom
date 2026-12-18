# DSDACR, DSDATC and the blood colour tables

`DSDACR` defines the colour ranges used to recolour text (the extended HUD, menus, messages), and `DSDATC` says which range each text element uses.
Both are text lumps in the engine WAD; what they mean is described in [color_range.md](../../../color_range.md) and [text_color.md](../../../text_color.md).
This page adds how the code reads them, and the 256-byte blood colour lumps that the same code loads.

## Read by / written by

| Function | File | Role |
| --- | --- | --- |
| `dsda_LoadCRLump` (from `dsda_GenerateCRTable`) | `dsda/cr_table.cpp` | Reads `DSDACR`. |
| `dsda_CalculateFontBounds` | `dsda/cr_table.cpp` | Reads the font reference lump named in `DSDACR`. |
| `dsda_LoadCRLumps` | `dsda/cr_table.cpp` | Reads the blood colour lumps. |
| `dsda_LoadTextColor` | `dsda/text_color.cpp` | Reads `DSDATC`. |

Both are called from `V_InitColorTranslation` (`v_video.cpp`).

## Name and lookup

All are global lumps found by name: the first 8 characters, case ignored, the last lump of the name wins. Each lump is read whole from one WAD; nothing is merged.

| Name | Found by | Missing |
| --- | --- | --- |
| `DSDACR`, `DSDATC` | `W_GetNumForName` | Fatal. The engine WAD has both. |
| The font reference lump of the current game, named on line 1 of `DSDACR` | `W_GetNumForName` (`W_LumpByName` in `dsda_CalculateFontBounds`) | Fatal. |
| `CRGRAY`, `CRGREEN`, `CRBLUE2`, `CRYELLOW`, `CRBLACK`, `CRPURPLE`, `CRWHITE`, `CRORANGE` | `W_CheckNumForName` | The generated range is used. |

## DSDACR as read

The lump is read as text and split into lines at every CR or LF; empty lines disappear.

Line 1 is read with `sscanf("%8s %8s %8s")`: the reference lump names for Doom, Heretic and Hexen, at most 8 characters each.
Names that are not there keep their defaults (`STCFN065`, `FONTA33`, `FONTA33`).

Every other line is read with `sscanf("%d %i %i %i %i %i %i")`:

| Field | Read as | Allowed |
| --- | --- | --- |
| Range index | `%d`, decimal | 1...14 (`ColorRange::Brick` ... `ColorRange::White`). Range 0 (`Default`) cannot be changed. |
| r1 g1 b1 r2 g2 b2 | `%i`: decimal, `0x` hexadecimal, or octal with a leading `0` | 0...255 each. |

Anything after the seventh number (the comment) is ignored.

| Problem | Result |
| --- | --- |
| Fewer than seven numbers (also a line of spaces only) | Fatal: `DSDACR lump has unknown format!` |
| Index out of range | Fatal: `DSDACR index N is out of bounds!` |
| Colour out of range | Fatal: `DSDACR index N has color out of range (0-255)` |

A colour written with a leading zero, such as `010`, is octal (8), because of `%i`.

The reference lump is walked as a [patch](patch.md) without the `R_IsPatchLump` check, to find the lightest and darkest colours of the font.
The result of `DSDACR` is a table in memory, not a file.

## DSDATC as read

The lump is read as text and split into lines at every CR or LF; empty lines disappear.
A line that starts with `/` is a comment.
Every other line is read with `sscanf("%32s %d")`: a key of at most 32 characters, then a range number.

| Problem | Result |
| --- | --- |
| Not a key followed by a number | Fatal: `DSDATC lump has unknown format! (LINE)` |
| A key not in the code's list (`dsda_text_colors`, compared without case) | Fatal: `DSDATC lump has unknown key KEY!` |
| A range number out of range | Not checked; the number is used as it is. |

Anything after the number is ignored.
A key given twice takes the last value.

The keys are the 93 entries of `dsda_text_colors` (`dsda/text_color.cpp`), in its order. The compiled default is what a key keeps when the `DSDATC` that is read does not set it. Only one `DSDATC` is read (the last one, see [Name and lookup](#name-and-lookup)), so a PWAD's `DSDATC` replaces the engine WAD's whole: the keys it leaves out get the compiled defaults below, not the engine WAD's values.
The numbers are `ColorRange` values (`v_video.hpp`); see [text_color.md](../../../text_color.md) for the colours.

| Key | Compiled default |
| --- | --- |
| `exhud_time_label` | 3 (`ColorRange::Gray`). |
| `exhud_level_time` | 4 (`ColorRange::Green`). |
| `exhud_total_time` | 6 (`ColorRange::Gold`). |
| `exhud_demo_length` | 5 (`ColorRange::Brown`). |
| `exhud_armor_zero` | 3 (`ColorRange::Gray`). |
| `exhud_armor_one` | 4 (`ColorRange::Green`). |
| `exhud_armor_two` | 11 (`ColorRange::Lightblue`). |
| `exhud_command_entry` | 3 (`ColorRange::Gray`). |
| `exhud_command_queue` | 6 (`ColorRange::Gold`). |
| `exhud_coords_base` | 4 (`ColorRange::Green`). |
| `exhud_coords_mf50` | 3 (`ColorRange::Gray`). |
| `exhud_coords_sr40` | 4 (`ColorRange::Green`). |
| `exhud_coords_sr50` | 11 (`ColorRange::Lightblue`). |
| `exhud_coords_fast` | 7 (`ColorRange::Red`). |
| `exhud_fps_bad` | 7 (`ColorRange::Red`). |
| `exhud_fps_fine` | 3 (`ColorRange::Gray`). |
| `exhud_health_bad` | 7 (`ColorRange::Red`). |
| `exhud_health_warning` | 6 (`ColorRange::Gold`). |
| `exhud_health_ok` | 4 (`ColorRange::Green`). |
| `exhud_health_super` | 11 (`ColorRange::Lightblue`). |
| `exhud_line_close` | 4 (`ColorRange::Green`). |
| `exhud_line_far` | 3 (`ColorRange::Gray`). |
| `exhud_line_special` | 4 (`ColorRange::Green`). |
| `exhud_line_normal` | 3 (`ColorRange::Gray`). |
| `exhud_mobj_alive` | 4 (`ColorRange::Green`). |
| `exhud_mobj_dead` | 3 (`ColorRange::Gray`). |
| `exhud_player_damage` | 4 (`ColorRange::Green`). |
| `exhud_player_neutral` | 3 (`ColorRange::Gray`). |
| `exhud_ammo_label` | 3 (`ColorRange::Gray`). |
| `exhud_ammo_mana1` | 11 (`ColorRange::Lightblue`). |
| `exhud_ammo_mana2` | 4 (`ColorRange::Green`). |
| `exhud_ammo_value` | 3 (`ColorRange::Gray`). |
| `exhud_ammo_bad` | 7 (`ColorRange::Red`). |
| `exhud_ammo_warning` | 6 (`ColorRange::Gold`). |
| `exhud_ammo_ok` | 4 (`ColorRange::Green`). |
| `exhud_ammo_full` | 11 (`ColorRange::Lightblue`). |
| `exhud_render_label` | 3 (`ColorRange::Gray`). |
| `exhud_render_good` | 6 (`ColorRange::Gold`). |
| `exhud_render_bad` | 7 (`ColorRange::Red`). |
| `exhud_sector_active` | 7 (`ColorRange::Red`). |
| `exhud_sector_special` | 4 (`ColorRange::Green`). |
| `exhud_sector_normal` | 3 (`ColorRange::Gray`). |
| `exhud_speed_label` | 3 (`ColorRange::Gray`). |
| `exhud_speed_slow` | 6 (`ColorRange::Gold`). |
| `exhud_speed_normal` | 4 (`ColorRange::Green`). |
| `exhud_speed_fast` | 11 (`ColorRange::Lightblue`). |
| `exhud_totals_label` | 7 (`ColorRange::Red`). |
| `exhud_totals_value` | 6 (`ColorRange::Gold`). |
| `exhud_totals_max` | 11 (`ColorRange::Lightblue`). |
| `exhud_weapon_label` | 3 (`ColorRange::Gray`). |
| `exhud_weapon_owned` | 4 (`ColorRange::Green`). |
| `exhud_weapon_berserk` | 11 (`ColorRange::Lightblue`). |
| `exhud_attempts` | 3 (`ColorRange::Gray`). |
| `exhud_event_split` | 3 (`ColorRange::Gray`). |
| `exhud_line_activation` | 3 (`ColorRange::Gray`). |
| `exhud_local_time` | 3 (`ColorRange::Gray`). |
| `exhud_free_text` | 3 (`ColorRange::Gray`). |
| `hud_message` | 0 (`ColorRange::Default`). |
| `hud_secret_message` | 6 (`ColorRange::Gold`). |
| `map_coords` | 4 (`ColorRange::Green`). |
| `map_time_level` | 3 (`ColorRange::Gray`). |
| `map_time_total` | 3 (`ColorRange::Gray`). |
| `map_title` | 6 (`ColorRange::Gold`). |
| `map_totals_label` | 7 (`ColorRange::Red`). |
| `map_totals_value` | 3 (`ColorRange::Gray`). |
| `map_totals_max` | 11 (`ColorRange::Lightblue`). |
| `inter_split_normal` | 3 (`ColorRange::Gray`). |
| `inter_split_good` | 4 (`ColorRange::Green`). |
| `inter_split_best` | 6 (`ColorRange::Gold`). |
| `menu_title` | 6 (`ColorRange::Gold`). |
| `menu_tab` | 2 (`ColorRange::Tan`). |
| `menu_tab_highlight` | 6 (`ColorRange::Gold`). |
| `menu_label` | 7 (`ColorRange::Red`). |
| `menu_label_highlight` | 1 (`ColorRange::Brick`). |
| `menu_label_edit` | 3 (`ColorRange::Gray`). |
| `menu_value` | 4 (`ColorRange::Green`). |
| `menu_value_highlight` | 1 (`ColorRange::Brick`). |
| `menu_value_edit` | 3 (`ColorRange::Gray`). |
| `menu_info_highlight` | 1 (`ColorRange::Brick`). |
| `menu_info_edit` | 3 (`ColorRange::Gray`). |
| `menu_warning` | 7 (`ColorRange::Red`). |
| `menu_scrollbar` | 2 (`ColorRange::Tan`). Not in the engine WAD's `DSDATC`. |
| `stbar_health_bad` | 7 (`ColorRange::Red`). |
| `stbar_health_warning` | 6 (`ColorRange::Gold`). |
| `stbar_health_ok` | 4 (`ColorRange::Green`). |
| `stbar_health_super` | 8 (`ColorRange::Blue`). |
| `stbar_armor_zero` | 3 (`ColorRange::Gray`). |
| `stbar_armor_one` | 4 (`ColorRange::Green`). |
| `stbar_armor_two` | 8 (`ColorRange::Blue`). |
| `stbar_ammo_bad` | 7 (`ColorRange::Red`). |
| `stbar_ammo_warning` | 6 (`ColorRange::Gold`). |
| `stbar_ammo_ok` | 4 (`ColorRange::Green`). |
| `stbar_ammo_full` | 8 (`ColorRange::Blue`). |

## Blood colour lumps

`dsda_LoadCRLumps` loads eight optional colour translation lumps, looked up by name in the global namespace:
`CRGRAY`, `CRGREEN`, `CRBLUE2`, `CRYELLOW`, `CRBLACK`, `CRPURPLE`, `CRWHITE`, `CRORANGE`.

| Offset | Size | Type | Meaning |
| --- | --- | --- | --- |
| 0 | 256 | uint8[256] | Entry c is the palette index to draw instead of c. |

A lump is used only if it is exactly 256 bytes.
Otherwise the generated range of the same colour (gray, green, blue, yellow, black, purple, white, orange) is used.
They give the `ColorRange::Blood...` translations.

## Quirks

- `dsda_SplitString` (`dsda/utility.cpp`) sizes its list of lines by counting LF characters only, but splits at CR as well. A lump whose lines end with CR alone has more lines than the list has room for, and the list overflows.
- `dsda_CalculateFontBounds` divides by the difference between the lightest and the darkest font colour; a font of a single lightness divides by zero.

## Checked against

`dsda-doom.wad` (and `prboom2/data/lumps/dsdacr.lmp`, `dsdatc.lmp`):

- `DSDACR` has CR LF line ends; line 1 is `STCFN065 FONTA33 FONTA33`; 14 range lines follow, colours in hexadecimal with a comment, such as `1  0x47 0x00 0x00 0xFF 0xB8 0xB8 (BRICK)`. All pass the checks above.
- `DSDATC` has 15 comment lines and 92 entries, with range numbers 0...11.

No blood colour lump is in the repository.
