/**
 * FNaF4Cutscenes.h - GENERATED from the FNAF4 dump, do not edit.
 *
 * The "Cutscenes" frame (12) is a 5120x3840 world: the house
 * interior is ~200 "Backdrop" tiles (the walls, the grass, the room
 * pieces) plus the "Quick Backdrop" rectangles (each with its own
 * fill image stretched to its rect).  The entries keep the dump's
 * draw order (layer, then the instance order); the Backdrops use
 * their image's natural size, the Quick Backdrops the size from the
 * object's quickBackdrop block.
 *
 * Source: ctfak dump of "Five Nights at Freddys 4" -
 * FrameLayout/frame_12_Cutscenes.txt + JSON/application.json.
 * VS2010/C++03.
 */
#ifndef FNAF4_CUTSCENES_H
#define FNAF4_CUTSCENES_H

namespace fnaf {

struct F4CutInst {
    unsigned short img;
    short x, y;
    short w, h;
};

static const F4CutInst kF4CutWorld[] = {
    { 1019, 1026, -4, 4094, 2310 },
    { 1007, 2080, 760, 982, 710 },
    { 1008, 1026, 60, 3072, 710 },
    { 1039, 2040, 3080, 3180, 758 },
    { 1039, 2822, 2060, 1272, 1011 },
    { 1049, 4165, 3106, 268, 646 },
    { 1052, 3520, 3100, 268, 646 },
    { 1049, 2760, 3100, 268, 646 },
    { 1050, 3140, 3100, 268, 646 },
    { 1051, 4737, 3096, 268, 646 },
    { 1053, 4740, 3260, 272, 292 },
    { 1053, 4227, 3120, 272, 292 },
    { 1053, 3260, 3140, 272, 292 },
    { 1053, 3600, 3320, 272, 292 },
    { 1053, 2120, 3140, 272, 292 },
    { 1053, 2780, 3120, 272, 292 },
    { 1167, 2160, 1200, 113, 140 },
    { 1009, 1020, 0, 1032, 343 },
    { 1048, 4126, 3194, 232, 292 },
    { 1020, 1340, 772, 210, 1110 },
    { 1021, 1551, 1660, 3360, 222 },
    { 993, 1880, 720, 380, 100 },
    { 993, 2100, 720, 380, 100 },
    { 994, 2000, 800, 120, 740 },
    { 993, 2700, 720, 380, 100 },
    { 994, 2960, 800, 120, 740 },
    { 995, 2700, 880, 230, 360 },
    { 1004, 2140, 840, 158, 248 },
    { 1168, 2260, 1240, 127, 132 },
    { 993, 2040, 1440, 380, 100 },
    { 993, 2340, 1440, 380, 100 },
    { 993, 2600, 1440, 380, 100 },
    { 1005, 2050, 1, 1024, 343 },
    { 1009, 3074, 1, 1032, 343 },
    { 1006, 2360, 100, 158, 294 },
    { 1010, 3720, 240, 230, 360 },
    { 994, 3020, -220, 120, 740 },
    { 1012, 3360, 60, 132, 166 },
    { 1013, 3500, 340, 206, 166 },
    { 994, 3980, 80, 120, 740 },
    { 993, 3720, 720, 380, 100 },
    { 993, 3440, 720, 380, 100 },
    { 993, 3060, 720, 380, 100 },
    { 994, 1980, -240, 120, 740 },
    { 994, 960, -260, 120, 740 },
    { 1014, 1000, 400, 62, 242 },
    { 1015, 960, 640, 120, 176 },
    { 993, 1580, 720, 380, 100 },
    { 993, 920, 720, 380, 100 },
    { 1016, 1480, 160, 456, 266 },
    { 1017, 1220, 440, 456, 266 },
    { 1027, 1840, 860, 86, 92 },
    { 1018, 0, 0, 1024, 768 },
    { 1022, 1020, 1960, 4256, 348 },
    { 1011, 3160, 180, 158, 248 },
    { 1023, 1180, 820, 70, 708 },
    { 994, 4000, -440, 120, 740 },
    { 1025, 5040, 660, 70, 1298 },
    { 1023, 1660, 820, 70, 708 },
    { 1026, 260, 1540, 990, 222 },
    { 1027, 1780, 980, 86, 92 },
    { 1027, 1880, 1080, 86, 92 },
    { 1027, 1080, 940, 86, 92 },
    { 1027, 1020, 1080, 86, 92 },
    { 1027, 1060, 1220, 86, 92 },
    { 1027, 1800, 1280, 86, 92 },
    { 1026, 3080, 780, 990, 222 },
    { 1023, 4040, 800, 70, 708 },
    { 1023, 3080, 800, 70, 708 },
    { 1027, 1140, 1780, 86, 92 },
    { 1027, 1680, 1560, 86, 92 },
    { 1029, 964, 1741, 120, 126 },
    { 1020, 4700, 560, 210, 1110 },
    { 1030, 4100, -120, 1050, 888 },
    { 1031, 4100, 0, 1032, 343 },
    { 1027, 4180, 1400, 86, 92 },
    { 1027, 4120, 1260, 86, 92 },
    { 1027, 4340, 1300, 86, 92 },
    { 1029, 4904, 261, 120, 126 },
    { 1032, 4900, 280, 720, 232 },
    { 1033, 4800, 400, 720, 232 },
    { 1035, 3580, 1260, 425, 85 },
    { 1036, 3300, 780, 425, 365 },
    { 1037, 3140, 1380, 118, 118 },
    { 1037, 1740, 1120, 118, 118 },
    { 1037, 1220, 1840, 118, 118 },
    { 1037, 1660, 1800, 118, 118 },
    { 1037, 2900, 1800, 118, 118 },
    { 1037, 2400, 1540, 118, 118 },
    { 1037, 3200, 1240, 118, 118 },
    { 1037, 3400, 1360, 118, 118 },
    { 1037, 3800, 1080, 118, 118 },
    { 1037, 4200, 1080, 118, 118 },
    { 1037, 4120, 940, 118, 118 },
    { 1037, 4240, 840, 118, 118 },
    { 1038, 2040, 3740, 3248, 108 },
    { 1040, 5020, 3080, 100, 368 },
    { 188, 3068, 2700, 92, 368 },
    { 1041, 2052, 3080, 2988, 34 },
    { 1040, 2000, 3080, 100, 368 },
    { 1040, 2000, 3420, 100, 368 },
    { 1042, 2100, 3623, 488, 116 },
    { 1045, 4520, 3580, 360, 162 },
    { 1045, 3140, 3580, 360, 162 },
    { 1140, 3220, 2906, 360, 162 },
    { 1045, 3660, 3580, 360, 162 },
    { 1045, 2680, 3580, 360, 162 },
    { 1046, 4625, 3220, 268, 388 },
    { 1047, 3760, 3240, 268, 362 },
    { 1046, 3200, 3220, 268, 388 },
    { 1047, 2620, 3240, 268, 362 },
    { 188, 3068, 2340, 92, 368 },
    { 188, 4001, 2300, 92, 368 },
    { 188, 4001, 2395, 92, 368 },
    { 1137, 4045, 2762, 52, 310 },
    { 168, 3071, 2300, 1024, 98 },
    { 1141, 3320, 2600, 572, 32 },
    { 1141, 3320, 2760, 572, 32 },
    { 1166, 2240, 1300, 87, 132 },
    { 145, 2300, 1860, 720, 232 },
    { 1026, 3040, 1740, 990, 222 },
};
static const int kF4CutWorldCount = 121;

// the scene's ACTORS (the Active objects of the frame): the kids,
// the doors, the tears, the bullies, Foxy's scare.  "sc" is the
// scene bitmask (bit0=scene 0, bit1=1, bit2=2, bit3=3, bit4=5;
// 0xFF = every scene) and "ev" the event id the renderer resolves:
// 0 = always, 1 = the boy, 2 = the fox scare, 3 = the bully,
// 4 = the cry, 5 = the cry 3, 6 = the bullies carry, 7 = the kid stuck.
struct F4CutActor {
    unsigned short img;
    short x, y;
    unsigned short w, h;
    unsigned char  sc;
    unsigned char  ev;
};

static const F4CutActor kF4CutActors[] = {
    { 996, 3140, 880, 120, 126, 0xFF, 0 },
    { 1083, -811, -79, 812, 158, 0xFF, 0 },
    { 1107, -4, -4, 8, 8, 0xFF, 0 },
    { 1128, 3280, 3320, 324, 424, 0xFF, 0 },
    { 1130, 3020, 3320, 324, 424, 0xFF, 0 },
    { 1132, 2553, 3726, 934, 15, 0xFF, 0 },
    { 1163, 2456, 3288, 170, 95, 0x10, 7 },
    { 179, 4375, 3283, 400, 457, 0xFF, 0 },
    { 1169, 2120, 1300, 121, 132, 0xFF, 0 },
    { 1121, 4340, 1020, 150, 200, 0xFF, 0 },
    { 1123, 3309, 1146, 150, 200, 0xFF, 0 },
    { 281, 1194, 157, 201, 190, 0x02, 2 },
    { 1112, 1160, 113, 228, 266, 0xFF, 0 },
    { 1106, 2446, 760, 280, 32, 0xFF, 0 },
    { 1057, 2100, 3205, 324, 424, 0xFF, 0 },
    { 1028, 1792, 979, 60, 60, 0xFF, 0 },
    { 1028, 4131, 1261, 60, 60, 0xFF, 0 },
    { 996, 2360, 20, 120, 126, 0xFF, 0 },
    { 996, 1520, 200, 120, 126, 0xFF, 0 },
    { 996, 3060, 420, 120, 126, 0xFF, 0 },
    { 996, 2360, 1940, 120, 126, 0xFF, 0 },
    { 1034, 4720, 2020, 226, 32, 0xFF, 0 },
    { 1054, 2300, 3206, 324, 424, 0xFF, 0 },
    { 1143, 3340, 2600, 194, 175, 0xFF, 0 },
    { 1146, 3400, 2880, 196, 191, 0xFF, 0 },
    { 310, 3260, 2780, 137, 149, 0xFF, 0 },
    { 1147, 3460, 2460, 140, 153, 0xFF, 0 },
    { 1149, 3580, 2620, 140, 153, 0xFF, 0 },
    { 1059, 2500, 3080, 128, 145, 0xFF, 0 },
    { 1061, 2628, 3080, 128, 145, 0xFF, 0 },
    { 1063, 2756, 3080, 128, 145, 0xFF, 0 },
    { 1064, 2884, 3080, 128, 145, 0xFF, 0 },
    { 1029, 4553, 2636, 120, 126, 0xFF, 0 },
    { 1106, 2386, -280, 280, 32, 0xFF, 0 },
    { 1107, 2336, 616, 8, 8, 0xFF, 0 },
    { 1108, 2354, 990, 131, 77, 0x0A, 4 },
    { 1108, 4680, 3676, 131, 77, 0xFF, 0 },
    { 1108, 3920, 3000, 131, 77, 0x08, 5 },
    { 187, 2711, 983, 210, 165, 0x08, 3 },
    { 995, 2700, 880, 230, 360, 0xFF, 0 },
    { 996, 2760, 920, 120, 126, 0xFF, 0 },
    { 1120, 4260, 480, 130, 162, 0xFF, 0 },
    { 1126, 4820, 1680, 183, 171, 0xFF, 0 },
    { 1138, 3956, 2940, 89, 138, 0xFF, 0 },
    { 1144, 3620, 2420, 174, 189, 0xFF, 0 },
    { 1150, 3720, 2620, 142, 154, 0xFF, 0 },
    { 1148, 3600, 2856, 278, 213, 0xFF, 0 },
    { 170, 4283, 3458, 475, 289, 0x10, 6 },
    { 1159, 4360, 3480, 150, 200, 0x10, 6 },
    { 184, 2527, 3450, 500, 300, 0x10, 7 },
    { 1124, 2060, 1760, 188, 250, 0xFF, 0 },
    { 801, 520, -60, 124, 21, 0xFF, 0 },
    { 1067, 368, 348, 370, 21, 0xFF, 0 },
};
static const int kF4CutActorCount = 53;

// the dialogue: the frame-12 events carry the literal lines
// (act #88) with the speaker color (act #83).  "idx" is the dump's
// "text" counter value of the line (the actor rules use it).
struct F4CsLine {
    int          scene;
    int          idx;
    const char*  text;
    unsigned int  color;
};

static const F4CsLine kF4CsScript[] = {
    { 0, 1, "What did he do this time?", 0xFF57FFFFu },
    { 0, 2, "He locked you in your room again.", 0xFF57FFFFu },
    { 0, 3, "Don't be scared. I am here with you.", 0xFF57FFFFu },
    { 0, 5, "Tomorrow is another day.", 0xFF57FFFFu },
    { 1, 7, "You know he is hiding again.", 0xFF57FFFFu },
    { 1, 9, "He won't stop until you find him.", 0xFF57FFFFu },
    { 1, 11, "Over there.", 0xFF57FFFFu },
    { 1, 13, "He left without you.", 0xFF57FFFFu },
    { 1, 14, "He knows that you hate it here.", 0xFF57FFFFu },
    { 1, 15, "You are right beside the exit. If you run, you can make it.", 0xFF57FFFFu },
    { 1, 17, "Hurry, run toward the exit.", 0xFF57FFFFu },
    { 1, 19, "Be careful.", 0xFF57FFFFu },
    { 2, 21, "Where is your plush toy? Mine is Spring Bonnie.", 0xFFA0FFC0u },
    { 2, 22, "My Daddy says I have to be careful with him or I will pinch my finger.", 0xFFA0FFC0u },
    { 2, 23, "He is a finger trap, he says.", 0xFFA0FFC0u },
    { 2, 25, "Why are you crying? Don't you like my toy collection?", 0xFFA0C0FFu },
    { 2, 27, "Aren't you the kid who always hides under the table and cries?", 0xFFA0FFC0u },
    { 2, 28, "Hahaha! No one else is scared! Why are you? Stop being such a baby!", 0xFFA0FFC0u },
    { 2, 30, "Are you going to the party? Everyone is going to the party.", 0xFFFFA0FFu },
    { 2, 31, "Oh wait, you have to go! It's YOUR birthday! Haha!", 0xFFFFA0FFu },
    { 2, 33, "You'd better watch out! I hear they come to life at night.", 0xFFA0FFFFu },
    { 2, 34, "And if you die, they hide your body and never tell anyone.", 0xFFA0FFFFu },
    { 2, 35, "Why do you look so worried? See you at the party! Ha ha ha!", 0xFFA0FFFFu },
    { 3, 38, "NO! Don't you remember what you saw? The exit is the other way! Hurry and leave.", 0xFF57FFFFu },
    { 3, 40, "It's too late. Hurry the other way and find someone who will help! You know what will happen if he catches you!", 0xFF57FFFFu },
    { 3, 42, "You can find help if you can get past them. You have to be strong.", 0xFF57FFFFu },
    { 3, 44, "He hates you.", 0xFF57FFFFu },
    { 3, 46, "You have to get up.", 0xFF57FFFFu },
    { 3, 48, "You can get out this time, but you have to hurry.", 0xFF57FFFFu },
    { 3, 50, "Please let me out.", 0xFFFFFFFFu },
    { 3, 52, "PLEASE!", 0xFFFFFFFFu },
    { 3, 54, "...please let me out....", 0xFFFFFFFFu },
    { 5, 56, "Wow, your brother is kind of a baby isn't he?", 0xFFFFC057u },
    { 5, 57, "It's hilarious.", 0xFF787878u },
    { 5, 58, "Why don't we help him get a closer look! He will love it!", 0xFF787878u },
    { 5, 59, "No! Please!", 0xFFFFFFFFu },
    { 5, 60, "Come on guys, let's give this little man a lift. He wants to get up close and personal!", 0xFF787878u },
    { 5, 62, "No! I don't want to go!", 0xFFFFFFFFu },
    { 5, 63, "You heard the little man! He wants to get even closer! Ha ha ha!", 0xFF787878u },
    { 5, 65, "Hey guys, I think the little man said he wants to give Fredbear a big kiss!", 0xFF787878u },
    { 5, 66, "On THREE! One.... two.....", 0xFF787878u },
    { 5, 68, "These are my friends.", 0xFFFFFFFFu },
};
static const int kF4CsScriptCount = 42;

} // namespace fnaf

#endif // FNAF4_CUTSCENES_H
