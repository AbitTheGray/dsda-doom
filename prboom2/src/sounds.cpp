// SPDX-License-Identifier: GPL-2.0-or-later

/* DESCRIPTION:
 *      Created by a sound utility.
 *      Kept as a sample, DOOM2 sounds.
 */

// killough 5/3/98: reformatted

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doomtype.hpp"
#include "sounds.hpp"

//
// Information about all the music
//

musicinfo_t doom_S_music[] = {
	{nullptr},
	{"e1m1", 0},
	{"e1m2", 0},
	{"e1m3", 0},
	{"e1m4", 0},
	{"e1m5", 0},
	{"e1m6", 0},
	{"e1m7", 0},
	{"e1m8", 0},
	{"e1m9", 0},
	{"e2m1", 0},
	{"e2m2", 0},
	{"e2m3", 0},
	{"e2m4", 0},
	{"e2m5", 0},
	{"e2m6", 0},
	{"e2m7", 0},
	{"e2m8", 0},
	{"e2m9", 0},
	{"e3m1", 0},
	{"e3m2", 0},
	{"e3m3", 0},
	{"e3m4", 0},
	{"e3m5", 0},
	{"e3m6", 0},
	{"e3m7", 0},
	{"e3m8", 0},
	{"e3m9", 0},
	{"inter", 0},
	{"intro", 0},
	{"bunny", 0},
	{"victor", 0},
	{"introa", 0},
	{"runnin", 0},
	{"stalks", 0},
	{"countd", 0},
	{"betwee", 0},
	{"doom", 0},
	{"the_da", 0},
	{"shawn", 0},
	{"ddtblu", 0},
	{"in_cit", 0},
	{"dead", 0},
	{"stlks2", 0},
	{"theda2", 0},
	{"doom2", 0},
	{"ddtbl2", 0},
	{"runni2", 0},
	{"dead2", 0},
	{"stlks3", 0},
	{"romero", 0},
	{"shawn2", 0},
	{"messag", 0},
	{"count2", 0},
	{"ddtbl3", 0},
	{"ampie", 0},
	{"theda3", 0},
	{"adrian", 0},
	{"messg2", 0},
	{"romer2", 0},
	{"tense", 0},
	{"shawn3", 0},
	{"openin", 0},
	{"evil", 0},
	{"ultima", 0},
	{"read_m", 0},
	{"dm2ttl", 0},
	{"dm2int", 0},

	// custom music from MUSINFO lump
	{"musinfo", 0}
};


//
// Information about all the sfx
//

constinit EnumArray<sfxinfo_t, SfxId, SfxId::DoomCount> doom_S_sfx = {
	// S_sfx[0] needs to be a dummy for odd reasons.
	{"dsnone", 0, SfxId::None, -1, nullptr, 0, 0, ""},

	// Doom sounds
	{"dspistol", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsshotgn", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssgcock", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdshtgn", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdbopn", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdbcls", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdbload", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsplasma", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbfg", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssawup", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssawidl", 118, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssawful", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssawhit", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsrlaunc", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsrxplod", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsfirsht", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsfirxpl", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspstart", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspstop", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdoropn", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdorcls", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsstnmov", 119, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsswtchn", 78, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsswtchx", 78, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsplpain", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdmpain", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspopain", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsvipain", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnpain", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspepain", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsslop", 78, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsitemup", 78, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dswpnup", 78, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsoof", 96, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dstelept", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsposit1", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsposit2", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsposit3", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbgsit1", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbgsit2", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssgtsit", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dscacsit", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbrssit", 94, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dscybsit", 92, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsspisit", 90, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbspsit", 90, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dskntsit", 90, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsvilsit", 90, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmansit", 90, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspesit", 90, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssklatk", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssgtatk", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskepch", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsvilatk", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsclaw", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskeswg", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspldeth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspdiehi", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspodth1", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspodth2", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspodth3", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbgdth1", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbgdth2", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssgtdth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dscacdth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskldth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbrsdth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dscybdth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsspidth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbspdth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsvildth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dskntdth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspedth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskedth", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsposact", 120, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbgact", 120, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdmact", 120, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbspact", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbspwlk", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsvilact", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsnoway", 78, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbarexp", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dspunch", 64, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dshoof", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmetal", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dschgun", 64, SfxId::Pistol, 150, nullptr, 0, 0, ""},
	{"dstink", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbdopn", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbdcls", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsitmbk", 100, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsflame", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsflamst", 32, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsgetpow", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbospit", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsboscub", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbossit", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbospn", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsbosdth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmanatk", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmandth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dssssit", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsssdth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dskeenpn", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dskeendt", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskeact", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskesit", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsskeatk", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsradio", 60, SfxId::None, -1, nullptr, 0, 0, ""},

	// killough 11/98: dog sounds
	{"dsdgsit", 98, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdgatk", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdgact", 120, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdgdth", 70, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsdgpain", 96, SfxId::None, -1, nullptr, 0, 0, ""},

	// DSDA
	{"dssecret", 60, SfxId::None, -1, nullptr, 0, 0, ""},

	// Optional menu/intermission sounds
	{"dsmnuopn", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnucls", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnuact", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnubak", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnumov", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnusli", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnusel", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsmnuerr", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsinttic", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsinttot", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsintnex", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsintnet", 60, SfxId::None, -1, nullptr, 0, 0, ""},
	{"dsintdms", 60, SfxId::None, -1, nullptr, 0, 0, ""},

	// Everything from here up to 500 is reserved for future use.

	// Free slots for DEHEXTRA. Priorities should be overridden by user.
	// There is a gap present to accomodate Eternity Engine - see their commit
	// @ https://github.com/team-eternity/eternity/commit/b8fb8f71 - which  means
	// I must use desginated initializers, or else supply an exact number of dummy
	// entries to pad it out. Not sure which would be uglier to maintain. -SH
	{At(SfxId::Fre000), {"dsfre000", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre001), {"dsfre001", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre002), {"dsfre002", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre003), {"dsfre003", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre004), {"dsfre004", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre005), {"dsfre005", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre006), {"dsfre006", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre007), {"dsfre007", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre008), {"dsfre008", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre009), {"dsfre009", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre010), {"dsfre010", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre011), {"dsfre011", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre012), {"dsfre012", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre013), {"dsfre013", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre014), {"dsfre014", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre015), {"dsfre015", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre016), {"dsfre016", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre017), {"dsfre017", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre018), {"dsfre018", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre019), {"dsfre019", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre020), {"dsfre020", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre021), {"dsfre021", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre022), {"dsfre022", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre023), {"dsfre023", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre024), {"dsfre024", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre025), {"dsfre025", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre026), {"dsfre026", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre027), {"dsfre027", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre028), {"dsfre028", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre029), {"dsfre029", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre030), {"dsfre030", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre031), {"dsfre031", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre032), {"dsfre032", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre033), {"dsfre033", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre034), {"dsfre034", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre035), {"dsfre035", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre036), {"dsfre036", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre037), {"dsfre037", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre038), {"dsfre038", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre039), {"dsfre039", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre040), {"dsfre040", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre041), {"dsfre041", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre042), {"dsfre042", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre043), {"dsfre043", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre044), {"dsfre044", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre045), {"dsfre045", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre046), {"dsfre046", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre047), {"dsfre047", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre048), {"dsfre048", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre049), {"dsfre049", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre050), {"dsfre050", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre051), {"dsfre051", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre052), {"dsfre052", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre053), {"dsfre053", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre054), {"dsfre054", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre055), {"dsfre055", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre056), {"dsfre056", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre057), {"dsfre057", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre058), {"dsfre058", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre059), {"dsfre059", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre060), {"dsfre060", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre061), {"dsfre061", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre062), {"dsfre062", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre063), {"dsfre063", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre064), {"dsfre064", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre065), {"dsfre065", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre066), {"dsfre066", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre067), {"dsfre067", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre068), {"dsfre068", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre069), {"dsfre069", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre070), {"dsfre070", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre071), {"dsfre071", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre072), {"dsfre072", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre073), {"dsfre073", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre074), {"dsfre074", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre075), {"dsfre075", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre076), {"dsfre076", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre077), {"dsfre077", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre078), {"dsfre078", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre079), {"dsfre079", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre080), {"dsfre080", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre081), {"dsfre081", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre082), {"dsfre082", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre083), {"dsfre083", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre084), {"dsfre084", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre085), {"dsfre085", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre086), {"dsfre086", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre087), {"dsfre087", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre088), {"dsfre088", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre089), {"dsfre089", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre090), {"dsfre090", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre091), {"dsfre091", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre092), {"dsfre092", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre093), {"dsfre093", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre094), {"dsfre094", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre095), {"dsfre095", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre096), {"dsfre096", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre097), {"dsfre097", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre098), {"dsfre098", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre099), {"dsfre099", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre100), {"dsfre100", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre101), {"dsfre101", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre102), {"dsfre102", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre103), {"dsfre103", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre104), {"dsfre104", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre105), {"dsfre105", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre106), {"dsfre106", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre107), {"dsfre107", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre108), {"dsfre108", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre109), {"dsfre109", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre110), {"dsfre110", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre111), {"dsfre111", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre112), {"dsfre112", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre113), {"dsfre113", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre114), {"dsfre114", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre115), {"dsfre115", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre116), {"dsfre116", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre117), {"dsfre117", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre118), {"dsfre118", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre119), {"dsfre119", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre120), {"dsfre120", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre121), {"dsfre121", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre122), {"dsfre122", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre123), {"dsfre123", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre124), {"dsfre124", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre125), {"dsfre125", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre126), {"dsfre126", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre127), {"dsfre127", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre128), {"dsfre128", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre129), {"dsfre129", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre130), {"dsfre130", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre131), {"dsfre131", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre132), {"dsfre132", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre133), {"dsfre133", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre134), {"dsfre134", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre135), {"dsfre135", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre136), {"dsfre136", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre137), {"dsfre137", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre138), {"dsfre138", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre139), {"dsfre139", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre140), {"dsfre140", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre141), {"dsfre141", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre142), {"dsfre142", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre143), {"dsfre143", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre144), {"dsfre144", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre145), {"dsfre145", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre146), {"dsfre146", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre147), {"dsfre147", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre148), {"dsfre148", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre149), {"dsfre149", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre150), {"dsfre150", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre151), {"dsfre151", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre152), {"dsfre152", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre153), {"dsfre153", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre154), {"dsfre154", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre155), {"dsfre155", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre156), {"dsfre156", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre157), {"dsfre157", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre158), {"dsfre158", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre159), {"dsfre159", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre160), {"dsfre160", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre161), {"dsfre161", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre162), {"dsfre162", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre163), {"dsfre163", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre164), {"dsfre164", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre165), {"dsfre165", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre166), {"dsfre166", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre167), {"dsfre167", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre168), {"dsfre168", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre169), {"dsfre169", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre170), {"dsfre170", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre171), {"dsfre171", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre172), {"dsfre172", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre173), {"dsfre173", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre174), {"dsfre174", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre175), {"dsfre175", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre176), {"dsfre176", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre177), {"dsfre177", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre178), {"dsfre178", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre179), {"dsfre179", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre180), {"dsfre180", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre181), {"dsfre181", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre182), {"dsfre182", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre183), {"dsfre183", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre184), {"dsfre184", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre185), {"dsfre185", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre186), {"dsfre186", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre187), {"dsfre187", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre188), {"dsfre188", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre189), {"dsfre189", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre190), {"dsfre190", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre191), {"dsfre191", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre192), {"dsfre192", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre193), {"dsfre193", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre194), {"dsfre194", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre195), {"dsfre195", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre196), {"dsfre196", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre197), {"dsfre197", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre198), {"dsfre198", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
	{At(SfxId::Fre199), {"dsfre199", 127, SfxId::None, -1, nullptr, 0, 0, ""}},
};

// An entry of doom_disambiguated_sfx: the logical name `tag` for the Doom sound `id`.
[[nodiscard]]
static constexpr sfxinfo_t DisambiguatedSfx(const SfxId id, const char* const tag)
{
	return {"", 0, id, 0, nullptr, 0, 0, tag};
}

// ZDoom-style logical sound names, each linked to the Doom sound it plays (upstream commit 625cd753c,
// "Prepare disambiguated sfx table"). Nothing uses them yet; kept for a future SNDINFO-style lookup.
[[maybe_unused]] static sfxinfo_t doom_disambiguated_sfx[] = {
	DisambiguatedSfx(SfxId::Pistol, "weapons/pistol"),
	DisambiguatedSfx(SfxId::Pistol, "grunt/attack"),
	DisambiguatedSfx(SfxId::Pistol, "menu/choose"),
	DisambiguatedSfx(SfxId::Pistol, "intermission/tick"),

	DisambiguatedSfx(SfxId::Shotgn, "weapons/shotgf"),
	DisambiguatedSfx(SfxId::Shotgn, "shotguy/attack"),
	DisambiguatedSfx(SfxId::Shotgn, "chainguy/attack"),
	DisambiguatedSfx(SfxId::Shotgn, "spider/attack"),
	DisambiguatedSfx(SfxId::Shotgn, "wolfss/attack"),

	DisambiguatedSfx(SfxId::Sgcock, "weapons/shotgr"),
	DisambiguatedSfx(SfxId::Sgcock, "intermission/paststats"),
	DisambiguatedSfx(SfxId::Sgcock, "intermission/pastcoopstats"),

	DisambiguatedSfx(SfxId::Dshtgn, "weapons/sshotf"),

	DisambiguatedSfx(SfxId::Dbopn, "weapons/sshoto"),

	DisambiguatedSfx(SfxId::Dbcls, "weapons/sshotc"),

	DisambiguatedSfx(SfxId::Dbload, "weapons/sshotl"),

	DisambiguatedSfx(SfxId::Plasma, "weapons/plasmaf"),
	DisambiguatedSfx(SfxId::Plasma, "baby/attack"),

	DisambiguatedSfx(SfxId::Bfg, "weapons/bfgf"),

	DisambiguatedSfx(SfxId::Sawup, "weapons/sawup"),

	DisambiguatedSfx(SfxId::Sawidl, "weapons/sawidle"),

	DisambiguatedSfx(SfxId::Sawful, "weapons/sawfull"),

	DisambiguatedSfx(SfxId::Sawhit, "weapons/sawhit"),

	DisambiguatedSfx(SfxId::Rlaunc, "weapons/rocklf"),

	DisambiguatedSfx(SfxId::Rxplod, "weapons/bfgx"),

	DisambiguatedSfx(SfxId::Firsht, "baron/attack"),
	DisambiguatedSfx(SfxId::Firsht, "fatso/attack"),
	DisambiguatedSfx(SfxId::Firsht, "imp/attack"),
	DisambiguatedSfx(SfxId::Firsht, "caco/attack"),

	DisambiguatedSfx(SfxId::Firxpl, "weapons/plasmax"),
	DisambiguatedSfx(SfxId::Firxpl, "fatso/shotx"),
	DisambiguatedSfx(SfxId::Firxpl, "imp/shotx"),
	DisambiguatedSfx(SfxId::Firxpl, "caco/shotx"),
	DisambiguatedSfx(SfxId::Firxpl, "baron/shotx"),
	DisambiguatedSfx(SfxId::Firxpl, "skull/death"),
	DisambiguatedSfx(SfxId::Firxpl, "baby/shotx"),
	DisambiguatedSfx(SfxId::Firxpl, "brain/cubeboom"),

	DisambiguatedSfx(SfxId::Pstart, "plats/pt1_strt"),

	DisambiguatedSfx(SfxId::Pstop, "plats/pt1_stop"),
	DisambiguatedSfx(SfxId::Pstop, "menu/cursor"),

	DisambiguatedSfx(SfxId::Doropn, "doors/dr1_open"),

	DisambiguatedSfx(SfxId::Dorcls, "doors/dr1_clos"),

	DisambiguatedSfx(SfxId::Stnmov, "plats/pt1_mid"),
	DisambiguatedSfx(SfxId::Stnmov, "menu/change"),

	DisambiguatedSfx(SfxId::Swtchn, "switches/normbutn"),
	DisambiguatedSfx(SfxId::Swtchn, "menu/activate"),
	DisambiguatedSfx(SfxId::Swtchn, "menu/backup"),
	DisambiguatedSfx(SfxId::Swtchn, "menu/prompt"),

	DisambiguatedSfx(SfxId::Swtchx, "switches/exitbutn"),
	DisambiguatedSfx(SfxId::Swtchx, "menu/dismiss"),
	DisambiguatedSfx(SfxId::Swtchx, "menu/clear"),

	DisambiguatedSfx(SfxId::Plpain, "*pain100"),
	DisambiguatedSfx(SfxId::Plpain, "*pain75"),
	DisambiguatedSfx(SfxId::Plpain, "*pain50"),
	DisambiguatedSfx(SfxId::Plpain, "*pain25"),

	DisambiguatedSfx(SfxId::Dmpain, "demon/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "spectre/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "caco/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "baron/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "knight/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "skull/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "spider/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "baby/pain"),
	DisambiguatedSfx(SfxId::Dmpain, "cyber/pain"),

	DisambiguatedSfx(SfxId::Popain, "grunt/pain"),
	DisambiguatedSfx(SfxId::Popain, "shotguy/pain"),
	DisambiguatedSfx(SfxId::Popain, "skeleton/pain"),
	DisambiguatedSfx(SfxId::Popain, "chainguy/pain"),
	DisambiguatedSfx(SfxId::Popain, "imp/pain"),
	DisambiguatedSfx(SfxId::Popain, "wolfss/pain"),

	DisambiguatedSfx(SfxId::Vipain, "vile/pain"),

	DisambiguatedSfx(SfxId::Mnpain, "fatso/pain"),

	DisambiguatedSfx(SfxId::Pepain, "pain/pain"),

	DisambiguatedSfx(SfxId::Slop, "*gibbed"),
	DisambiguatedSfx(SfxId::Slop, "misc/gibbed"),
	DisambiguatedSfx(SfxId::Slop, "vile/raise"),
	DisambiguatedSfx(SfxId::Slop, "intermission/pastdmstats"),

	DisambiguatedSfx(SfxId::Itemup, "misc/i_pkup"),
	DisambiguatedSfx(SfxId::Itemup, "misc/k_pkup"),
	DisambiguatedSfx(SfxId::Itemup, "misc/health_pkup"),
	DisambiguatedSfx(SfxId::Itemup, "misc/armor_pkup"),
	DisambiguatedSfx(SfxId::Itemup, "misc/ammo_pkup"),

	DisambiguatedSfx(SfxId::Wpnup, "misc/w_pkup"),

	DisambiguatedSfx(SfxId::Oof, "*grunt"),
	DisambiguatedSfx(SfxId::Oof, "*land"),
	DisambiguatedSfx(SfxId::Oof, "menu/invalid"),

	DisambiguatedSfx(SfxId::Telept, "misc/teleport"),
	DisambiguatedSfx(SfxId::Telept, "brain/spawn"),

	DisambiguatedSfx(SfxId::Posit1, "grunt/sight1"),
	DisambiguatedSfx(SfxId::Posit1, "shotguy/sight1"),
	DisambiguatedSfx(SfxId::Posit1, "chainguy/sight1"),

	DisambiguatedSfx(SfxId::Posit2, "grunt/sight2"),
	DisambiguatedSfx(SfxId::Posit2, "shotguy/sight2"),
	DisambiguatedSfx(SfxId::Posit2, "chainguy/sight2"),

	DisambiguatedSfx(SfxId::Posit3, "grunt/sight3"),
	DisambiguatedSfx(SfxId::Posit3, "shotguy/sight3"),
	DisambiguatedSfx(SfxId::Posit3, "chainguy/sight3"),

	DisambiguatedSfx(SfxId::Bgsit1, "imp/sight1"),

	DisambiguatedSfx(SfxId::Bgsit2, "imp/sight2"),

	DisambiguatedSfx(SfxId::Sgtsit, "demon/sight"),
	DisambiguatedSfx(SfxId::Sgtsit, "spectre/sight"),

	DisambiguatedSfx(SfxId::Cacsit, "caco/sight"),

	DisambiguatedSfx(SfxId::Brssit, "baron/sight"),

	DisambiguatedSfx(SfxId::Cybsit, "cyber/sight"),

	DisambiguatedSfx(SfxId::Spisit, "spider/sight"),

	DisambiguatedSfx(SfxId::Bspsit, "baby/sight"),

	DisambiguatedSfx(SfxId::Kntsit, "knight/sight"),

	DisambiguatedSfx(SfxId::Vilsit, "vile/sight"),

	DisambiguatedSfx(SfxId::Mansit, "fatso/sight"),

	DisambiguatedSfx(SfxId::Pesit, "pain/sight"),

	DisambiguatedSfx(SfxId::Sklatk, "skull/melee"),

	DisambiguatedSfx(SfxId::Sgtatk, "demon/melee"),
	DisambiguatedSfx(SfxId::Sgtatk, "spectre/melee"),

	DisambiguatedSfx(SfxId::Skepch, "skeleton/melee"),

	DisambiguatedSfx(SfxId::Vilatk, "vile/start"),

	DisambiguatedSfx(SfxId::Claw, "imp/melee"),
	DisambiguatedSfx(SfxId::Claw, "baron/melee"),

	DisambiguatedSfx(SfxId::Skeswg, "skeleton/swing"),

	DisambiguatedSfx(SfxId::Pldeth, "*death"),
	DisambiguatedSfx(SfxId::Pldeth, "intermission/cooptotal"),

	DisambiguatedSfx(SfxId::Pdiehi, "*xdeath"),

	DisambiguatedSfx(SfxId::Podth1, "grunt/death1"),
	DisambiguatedSfx(SfxId::Podth1, "shotguy/death1"),
	DisambiguatedSfx(SfxId::Podth1, "chainguy/death1"),

	DisambiguatedSfx(SfxId::Podth2, "grunt/death2"),
	DisambiguatedSfx(SfxId::Podth2, "shotguy/death2"),
	DisambiguatedSfx(SfxId::Podth2, "chainguy/death2"),

	DisambiguatedSfx(SfxId::Podth3, "grunt/death3"),
	DisambiguatedSfx(SfxId::Podth3, "shotguy/death3"),
	DisambiguatedSfx(SfxId::Podth3, "chainguy/death3"),

	DisambiguatedSfx(SfxId::Bgdth1, "imp/death1"),

	DisambiguatedSfx(SfxId::Bgdth2, "imp/death2"),

	DisambiguatedSfx(SfxId::Sgtdth, "demon/death"),
	DisambiguatedSfx(SfxId::Sgtdth, "spectre/death"),

	DisambiguatedSfx(SfxId::Cacdth, "caco/death"),

	DisambiguatedSfx(SfxId::Skldth, "misc/unused"),

	DisambiguatedSfx(SfxId::Brsdth, "baron/death"),

	DisambiguatedSfx(SfxId::Cybdth, "cyber/death"),

	DisambiguatedSfx(SfxId::Spidth, "spider/death"),

	DisambiguatedSfx(SfxId::Bspdth, "baby/death"),

	DisambiguatedSfx(SfxId::Vildth, "vile/death"),

	DisambiguatedSfx(SfxId::Kntdth, "knight/death"),

	DisambiguatedSfx(SfxId::Pedth, "pain/death"),

	DisambiguatedSfx(SfxId::Skedth, "skeleton/death"),

	DisambiguatedSfx(SfxId::Posact, "grunt/active"),
	DisambiguatedSfx(SfxId::Posact, "shotguy/active"),
	DisambiguatedSfx(SfxId::Posact, "fatso/active"),
	DisambiguatedSfx(SfxId::Posact, "chainguy/active"),
	DisambiguatedSfx(SfxId::Posact, "wolfss/active"),

	DisambiguatedSfx(SfxId::Bgact, "imp/active"),

	DisambiguatedSfx(SfxId::Dmact, "demon/active"),
	DisambiguatedSfx(SfxId::Dmact, "spectre/active"),
	DisambiguatedSfx(SfxId::Dmact, "caco/active"),
	DisambiguatedSfx(SfxId::Dmact, "baron/active"),
	DisambiguatedSfx(SfxId::Dmact, "knight/active"),
	DisambiguatedSfx(SfxId::Dmact, "skull/active"),
	DisambiguatedSfx(SfxId::Dmact, "spider/active"),
	DisambiguatedSfx(SfxId::Dmact, "cyber/active"),
	DisambiguatedSfx(SfxId::Dmact, "pain/active"),

	DisambiguatedSfx(SfxId::Bspact, "baby/active"),

	DisambiguatedSfx(SfxId::Bspwlk, "baby/walk"),

	DisambiguatedSfx(SfxId::Vilact, "vile/active"),

	DisambiguatedSfx(SfxId::Noway, "*usefail"),
	DisambiguatedSfx(SfxId::Noway, "misc/keytry"),

	DisambiguatedSfx(SfxId::Barexp, "weapons/rocklx"),
	DisambiguatedSfx(SfxId::Barexp, "vile/stop"),
	DisambiguatedSfx(SfxId::Barexp, "skeleton/tracex"),
	DisambiguatedSfx(SfxId::Barexp, "world/barrelx"),
	DisambiguatedSfx(SfxId::Barexp, "misc/brainexplode"),
	DisambiguatedSfx(SfxId::Barexp, "intermission/nextstage"),

	DisambiguatedSfx(SfxId::Punch, "*fist"),

	DisambiguatedSfx(SfxId::Hoof, "cyber/hoof"),

	DisambiguatedSfx(SfxId::Metal, "spider/walk"),

	DisambiguatedSfx(SfxId::Chgun, "weapons/chngun"), // -> chgun -> pistol

	DisambiguatedSfx(SfxId::Tink, "misc/chat2"),

	DisambiguatedSfx(SfxId::Bdopn, "doors/dr2_open"),

	DisambiguatedSfx(SfxId::Bdcls, "doors/dr2_clos"),

	DisambiguatedSfx(SfxId::Itmbk, "misc/spawn"),

	DisambiguatedSfx(SfxId::Flame, "vile/firecrkl"),

	DisambiguatedSfx(SfxId::Flamst, "vile/firestrt"),

	DisambiguatedSfx(SfxId::Getpow, "misc/p_pkup"),

	DisambiguatedSfx(SfxId::Bospit, "brain/spit"),

	DisambiguatedSfx(SfxId::Boscub, "brain/cube"),

	DisambiguatedSfx(SfxId::Bossit, "brain/sight"),

	DisambiguatedSfx(SfxId::Bospn, "brain/pain"),

	DisambiguatedSfx(SfxId::Bosdth, "brain/death"),

	DisambiguatedSfx(SfxId::Manatk, "fatso/raiseguns"),

	DisambiguatedSfx(SfxId::Mandth, "fatso/death"),

	DisambiguatedSfx(SfxId::Sssit, "wolfss/sight"),

	DisambiguatedSfx(SfxId::Ssdth, "wolfss/death"),

	DisambiguatedSfx(SfxId::Keenpn, "keen/pain"),

	DisambiguatedSfx(SfxId::Keendt, "keen/death"),

	DisambiguatedSfx(SfxId::Skeact, "skeleton/active"),

	DisambiguatedSfx(SfxId::Skesit, "skeleton/sight"),

	DisambiguatedSfx(SfxId::Skeatk, "skeleton/attack"),

	DisambiguatedSfx(SfxId::Radio, "misc/chat"),

	DisambiguatedSfx(SfxId::Dgsit, "dog/sight"),

	DisambiguatedSfx(SfxId::Dgatk, "dog/attack"),

	DisambiguatedSfx(SfxId::Dgact, "dog/active"),

	DisambiguatedSfx(SfxId::Dgdth, "dog/death"),

	DisambiguatedSfx(SfxId::Dgpain, "dog/pain"),

	DisambiguatedSfx(SfxId::Secret, "misc/secret"),
};
