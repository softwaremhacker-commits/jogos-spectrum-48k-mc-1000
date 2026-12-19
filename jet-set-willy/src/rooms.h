/* Gerado por tools/gen_rooms.py - layouts originais,
 * 40 salas 8x5. Nao editar a mao; regenerar. */
#define ROOM_COUNT 40
#define ITEM_TOTAL 66
#define START_ROOM 9
#define BED_ROOM 8
struct plat { unsigned char x, y, len, type; };
struct guard { unsigned char x, y, x2, y2, type, speed; };
struct ritem { unsigned char x, y, type; };
struct decor { unsigned char x, y, type; };
struct room {
    const char *name;
    unsigned char theme, top_gap, bot_gap, rope;
    unsigned char nplat, nguard, nitem, ndecor;
    const struct plat *plats;
    const struct guard *guards;
    const struct ritem *items;
    const struct decor *decors;
};
static const struct plat plats0[] = { {1,16,9,3}, {10,13,9,2}, {19,10,7,2}, {11,7,8,2}, {3,4,8,2}, {1,13,6,2} };
static const struct guard guards0[] = { {10,90,40,90,7,8}, {10,114,64,114,5,8} };
static const struct ritem items0[] = { {16,118,0}, {112,46,3} };
static const struct decor decors0[] = { {2,2,4}, {11,7,5}, {20,12,6} };
static const struct plat plats1[] = { {20,16,7,2}, {12,13,8,2}, {4,10,9,2}, {13,7,8,5}, {21,4,9,2} };
static const struct guard guards1[] = { {106,42,152,42,6,8} };
static const struct ritem items1[] = { {48,70,1} };
static const struct decor decors1[] = { {9,3,4}, {18,8,5}, {27,13,6} };
static const struct plat plats2[] = { {7,16,7,2}, {15,13,9,2}, {9,10,8,2}, {16,7,8,2}, {8,4,7,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7}, {14,18,3,6} };
static const struct guard guards2[] = { {130,42,176,42,1,12} };
static const struct ritem items2[] = { {88,22,2}, {160,94,5} };
static const struct decor decors2[] = { {16,4,4}, {25,9,5}, {7,2,6} };
static const struct plat plats3[] = { {14,16,9,2}, {7,13,7,2}, {14,10,9,2}, {6,7,8,4}, {14,4,8,2}, {1,10,6,5} };
static const struct guard guards3[] = { {10,66,40,66,5,12}, {200,30,200,110,5,9} };
static const struct ritem items3[] = { {144,118,3}, {96,46,6} };
static const struct decor decors3[] = { {23,5,4}, {5,10,5}, {14,3,6} };
static const struct plat plats4[] = { {2,16,9,2}, {10,13,8,2}, {19,10,7,2}, {10,7,8,2}, {3,4,9,2}, {1,13,6,2} };
static const struct guard guards4[] = { {82,42,128,42,7,10}, {18,114,72,114,0,8} };
static const struct ritem items4[] = { {192,70,4} };
static const struct decor decors4[] = { {3,6,4}, {12,11,5}, {21,4,6} };
static const struct plat plats5[] = { {19,16,8,2}, {12,13,8,2}, {4,10,9,5}, {12,7,7,2}, {20,4,8,2}, {8,18,3,6}, {24,18,2,6} };
static const struct guard guards5[] = { {98,90,144,90,2,8} };
static const struct ritem items5[] = { {200,118,5}, {120,46,0} };
static const struct decor decors5[] = { {10,7,5}, {19,12,6}, {28,5,7} };
static const struct plat plats6[] = { {7,16,8,2}, {17,13,8,3}, {8,10,9,2}, {16,7,9,2}, {9,4,7,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7} };
static const struct guard guards6[] = { {130,42,184,42,5,12}, {138,90,184,90,4,10} };
static const struct ritem items6[] = { {64,118,6}, {144,46,1} };
static const struct decor decors6[] = { {17,8,4}, {26,13,5}, {8,6,6} };
static const struct plat plats7[] = { {14,16,7,2}, {7,13,9,2}, {14,10,7,2}, {6,7,9,2}, {13,4,7,2} };
static const struct guard guards7[] = { {114,66,152,66,7,10} };
static const struct ritem items7[] = { {128,22,7} };
static const struct decor decors7[] = { {24,9,5}, {6,2,6}, {15,7,7} };
static const struct plat plats8[] = { {2,16,8,2}, {10,13,8,2}, {18,10,8,2}, {10,7,8,2}, {4,4,8,2}, {1,13,6,2}, {25,10,6,2}, {20,18,3,6} };
static const struct guard guards8[] = { {72,138,104,138,8,10} };
static const struct ritem items8[] = { {168,70,0} };
static const struct decor decors8[] = { {4,10,0}, {13,3,1}, {22,8,2} };
static const struct plat plats9[] = { {20,16,8,2}, {13,13,8,5}, {4,10,9,2}, {12,7,8,2}, {21,4,9,4} };
static const struct guard guards9[] = { {170,18,224,18,6,12}, {200,30,200,110,0,9}, {34,66,88,66,6,12} };
static const struct ritem items9[] = { {128,46,1}, {152,94,4} };
static const struct decor decors9[] = { {11,11,1}, {20,4,2}, {2,9,3} };
static const struct plat plats10[] = { {9,16,8,2}, {17,13,8,2}, {8,10,8,2}, {15,7,8,2}, {8,4,9,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7} };
static const struct guard guards10[] = { {138,90,184,90,7,8} };
static const struct ritem items10[] = { {104,70,2} };
static const struct decor decors10[] = { {18,12,0}, {27,5,1}, {9,10,2} };
static const struct plat plats11[] = { {15,16,7,2}, {6,13,8,2}, {15,10,8,2}, {6,7,9,2}, {14,4,9,2}, {14,18,2,6} };
static const struct guard guards11[] = { {50,42,104,42,3,10} };
static const struct ritem items11[] = { {168,70,3}, {152,118,6} };
static const struct decor decors11[] = { {25,13,2}, {7,6,3}, {16,11,4} };
static const struct plat plats12[] = { {2,16,8,2}, {11,13,7,2}, {17,10,8,3}, {9,7,8,2}, {4,4,9,2}, {1,13,6,2}, {24,18,2,6} };
static const struct guard guards12[] = { {90,90,128,90,6,12}, {34,18,88,18,6,12} };
static const struct ritem items12[] = { {24,118,4}, {96,46,7} };
static const struct decor decors12[] = { {5,2,3}, {14,7,4}, {23,12,5} };
static const struct plat plats13[] = { {20,16,7,5}, {11,13,7,2}, {4,10,7,2}, {12,7,7,2}, {21,4,9,2}, {1,10,6,5} };
static const struct guard guards13[] = { {10,66,40,66,6,8} };
static const struct ritem items13[] = { {64,70,5} };
static const struct decor decors13[] = { {12,3,2}, {21,8,3}, {3,13,4} };
static const struct plat plats14[] = { {8,16,7,2}, {17,13,7,2}, {8,10,8,2}, {15,7,8,2}, {8,4,8,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7}, {8,18,2,6} };
static const struct guard guards14[] = { {66,18,112,18,2,10}, {66,66,112,66,4,10} };
static const struct ritem items14[] = { {88,22,6}, {152,94,1} };
static const struct decor decors14[] = { {19,4,0}, {28,9,1}, {10,2,2} };
static const struct plat plats15[] = { {14,16,7,4}, {6,13,9,2}, {14,10,9,2}, {5,7,8,2}, {15,4,8,2} };
static const struct guard guards15[] = { {122,18,168,18,6,8}, {120,30,120,110,1,9} };
static const struct ritem items15[] = { {120,118,7}, {88,46,2} };
static const struct decor decors15[] = { {26,5,3}, {8,10,4}, {17,3,5} };
static const struct plat plats16[] = { {2,16,7,2}, {10,13,8,2}, {19,10,9,2}, {11,7,9,2}, {3,4,8,2}, {1,13,6,2} };
static const struct guard guards16[] = { {10,90,40,90,0,10} };
static const struct ritem items16[] = { {176,70,0} };
static const struct decor decors16[] = { {6,6,2}, {15,11,3}, {24,4,4} };
static const struct plat plats17[] = { {20,16,8,2}, {12,13,8,2}, {5,10,8,2}, {12,7,9,2}, {21,4,8,5}, {14,18,2,6} };
static const struct guard guards17[] = { {162,114,208,114,3,8} };
static const struct ritem items17[] = { {216,22,1}, {56,70,4} };
static const struct decor decors17[] = { {13,7,2}, {22,12,3}, {4,5,4} };
static const struct plat plats18[] = { {8,16,9,2}, {15,13,8,2}, {9,10,8,2}, {17,7,8,3}, {8,4,8,2}, {24,13,6,2}, {25,10,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7} };
static const struct guard guards18[] = { {74,66,120,66,1,10}, {122,90,168,90,1,10} };
static const struct ritem items18[] = { {128,94,2}, {88,22,5} };
static const struct decor decors18[] = { {20,8,3}, {2,13,4}, {11,6,5} };
static const struct plat plats19[] = { {14,16,7,2}, {5,13,8,2}, {15,10,7,2}, {6,7,8,2}, {15,4,7,2}, {5,18,2,6} };
static const struct guard guards19[] = { {114,114,152,114,7,12}, {42,90,88,90,1,8} };
static const struct ritem items19[] = { {64,46,3} };
static const struct decor decors19[] = { {27,9,3}, {9,2,4}, {18,7,5} };
static const struct plat plats20[] = { {3,16,7,2}, {9,13,8,2}, {18,10,7,2}, {9,7,8,2}, {3,4,8,2}, {1,13,6,2}, {8,18,2,6} };
static const struct guard guards20[] = { {74,42,120,42,3,8} };
static const struct ritem items20[] = { {48,22,4}, {112,94,7} };
static const struct decor decors20[] = { {7,10,3}, {16,3,4}, {25,8,5} };
static const struct plat plats21[] = { {20,16,7,2}, {13,13,8,4}, {4,10,9,2}, {13,7,9,5}, {21,4,9,2} };
static const struct guard guards21[] = { {34,66,88,66,1,10}, {120,30,120,110,7,9} };
static const struct ritem items21[] = { {40,70,5}, {192,118,0} };
static const struct decor decors21[] = { {14,11,1}, {23,4,2}, {5,9,3} };
static const struct plat plats22[] = { {8,16,8,2}, {17,13,8,2}, {8,10,9,2}, {15,7,8,2}, {9,4,8,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7} };
static const struct guard guards22[] = { {66,66,120,66,4,8} };
static const struct ritem items22[] = { {80,70,6} };
static const struct decor decors22[] = { {21,12,3}, {3,5,4}, {12,10,5} };
static const struct plat plats23[] = { {14,16,8,2}, {7,13,7,2}, {15,10,7,2}, {5,7,7,2}, {13,4,8,2}, {1,10,6,5}, {8,18,2,6} };
static const struct guard guards23[] = { {42,42,80,42,6,8} };
static const struct ritem items23[] = { {152,22,7}, {64,94,2} };
static const struct decor decors23[] = { {28,13,2}, {10,6,3}, {19,11,4} };
static const struct plat plats24[] = { {1,16,8,2}, {11,13,8,2}, {17,10,8,2}, {10,7,9,2}, {2,4,7,3}, {1,13,6,2} };
static const struct guard guards24[] = { {138,66,184,66,3,8}, {90,90,136,90,1,12}, {82,42,136,42,6,10} };
static const struct ritem items24[] = { {16,118,0}, {128,46,3} };
static const struct decor decors24[] = { {8,2,2}, {17,7,3}, {26,12,4} };
static const struct plat plats25[] = { {21,16,8,2}, {11,13,8,2}, {3,10,9,5}, {12,7,7,2}, {20,4,7,2} };
static const struct guard guards25[] = { {90,90,136,90,4,12} };
static const struct ritem items25[] = { {184,118,1} };
static const struct decor decors25[] = { {15,3,0}, {24,8,1}, {6,13,2} };
static const struct plat plats26[] = { {9,16,8,2}, {15,13,7,2}, {9,10,9,2}, {15,7,7,2}, {8,4,8,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7}, {8,18,3,6}, {24,18,2,6} };
static const struct guard guards26[] = { {66,18,112,18,6,10} };
static const struct ritem items26[] = { {88,22,2}, {152,94,5} };
static const struct decor decors26[] = { {22,4,0}, {4,9,1}, {13,2,2} };
static const struct plat plats27[] = { {14,16,8,2}, {5,13,9,2}, {14,10,7,4}, {6,7,9,2}, {13,4,8,2} };
static const struct guard guards27[] = { {114,114,160,114,7,8}, {200,30,200,110,4,9} };
static const struct ritem items27[] = { {136,22,3}, {152,70,6} };
static const struct decor decors27[] = { {2,5,6}, {11,10,7}, {20,3,0} };
static const struct plat plats28[] = { {2,16,8,2}, {10,13,8,2}, {17,10,8,2}, {9,7,8,2}, {2,4,8,2}, {1,13,6,2}, {25,10,6,2} };
static const struct guard guards28[] = { {202,66,232,66,7,10} };
static const struct ritem items28[] = { {56,118,4} };
static const struct decor decors28[] = { {9,6,6}, {18,11,7}, {27,4,0} };
static const struct plat plats29[] = { {20,16,7,2}, {11,13,9,5}, {4,10,9,2}, {12,7,9,2}, {21,4,9,2}, {8,18,3,6} };
static const struct guard guards29[] = { {34,66,88,66,0,10}, {162,114,200,114,4,10} };
static const struct ritem items29[] = { {112,46,5}, {120,94,0} };
static const struct decor decors29[] = { {16,7,7}, {25,12,0}, {7,5,1} };
static const struct plat plats30[] = { {8,16,8,3}, {16,13,9,2}, {8,10,7,2}, {16,7,8,2}, {9,4,8,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7} };
static const struct guard guards30[] = { {130,90,184,90,1,12}, {66,114,112,114,1,10} };
static const struct ritem items30[] = { {72,118,6}, {152,46,1} };
static const struct decor decors30[] = { {23,8,1}, {5,13,2}, {14,6,3} };
static const struct plat plats31[] = { {15,16,8,2}, {6,13,7,2}, {13,10,9,2}, {5,7,7,2}, {14,4,7,2} };
static const struct guard guards31[] = { {42,42,80,42,3,8} };
static const struct ritem items31[] = { {136,70,7} };
static const struct decor decors31[] = { {3,9,1}, {12,2,2}, {21,7,3} };
static const struct plat plats32[] = { {2,16,8,2}, {11,13,8,2}, {18,10,7,2}, {10,7,8,2}, {4,4,8,2}, {1,13,6,2}, {8,18,2,6} };
static const struct guard guards32[] = { {18,114,64,114,5,10} };
static const struct ritem items32[] = { {56,22,0}, {128,94,3} };
static const struct decor decors32[] = { {10,10,6}, {19,3,7}, {28,8,0} };
static const struct plat plats33[] = { {20,16,8,5}, {11,13,9,2}, {4,10,7,2}, {12,7,8,4}, {20,4,8,2}, {1,10,6,5}, {5,18,2,6} };
static const struct guard guards33[] = { {162,18,208,18,7,8}, {120,30,120,110,7,9} };
static const struct ritem items33[] = { {192,118,1}, {144,46,4} };
static const struct decor decors33[] = { {17,11,6}, {26,4,7}, {8,9,0} };
static const struct plat plats34[] = { {8,16,7,2}, {17,13,8,2}, {9,10,7,2}, {16,7,7,2}, {9,4,8,2}, {24,13,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7} };
static const struct guard guards34[] = { {74,18,120,18,5,10}, {194,90,224,90,4,12} };
static const struct ritem items34[] = { {112,70,2} };
static const struct decor decors34[] = { {24,12,6}, {6,5,7}, {15,10,0} };
static const struct plat plats35[] = { {14,16,9,2}, {7,13,9,2}, {13,10,9,2}, {5,7,9,2}, {15,4,8,2}, {20,18,2,6} };
static const struct guard guards35[] = { {58,90,112,90,1,12} };
static const struct ritem items35[] = { {120,118,3}, {64,46,6} };
static const struct decor decors35[] = { {4,13,6}, {13,6,7}, {22,11,0} };
static const struct plat plats36[] = { {1,16,8,2}, {11,13,8,3}, {17,10,7,2}, {10,7,9,2}, {3,4,9,2}, {1,13,6,2} };
static const struct guard guards36[] = { {26,18,80,18,2,10}, {138,66,176,66,4,12} };
static const struct ritem items36[] = { {16,118,4}, {112,46,7} };
static const struct decor decors36[] = { {11,2,1}, {20,7,2}, {2,12,3} };
static const struct plat plats37[] = { {21,16,7,2}, {12,13,9,2}, {5,10,9,2}, {12,7,7,2}, {20,4,8,5} };
static const struct guard guards37[] = { {162,18,208,18,2,10} };
static const struct ritem items37[] = { {176,22,5} };
static const struct decor decors37[] = { {18,3,6}, {27,8,7}, {9,13,0} };
static const struct plat plats38[] = { {8,16,8,2}, {15,13,8,2}, {8,10,7,2}, {17,7,8,2}, {8,4,8,2}, {24,13,6,2}, {25,10,6,2}, {26,18,1,7}, {25,17,1,7}, {24,16,1,7}, {20,18,2,6} };
static const struct guard guards38[] = { {202,66,232,66,2,8} };
static const struct ritem items38[] = { {224,70,6}, {72,70,1} };
static const struct decor decors38[] = { {25,4,6}, {7,9,7}, {16,2,0} };
static const struct plat plats39[] = { {14,16,8,2}, {5,13,8,2}, {14,10,7,2}, {5,7,9,2}, {14,4,8,4} };
static const struct guard guards39[] = { {114,114,160,114,4,8}, {200,30,200,110,7,9}, {42,90,88,90,2,10} };
static const struct ritem items39[] = { {80,46,7}, {88,94,2} };
static const struct decor decors39[] = { {5,5,5}, {14,10,6}, {23,3,7} };
static const struct room rooms[ROOM_COUNT] = {
    { "TORRE OESTE", 4, 255, 12, 15, 6, 2, 2, 3, plats0, guards0, items0, decors0 },
    { "TELHADO OESTE", 4, 255, 26, 255, 5, 1, 1, 3, plats1, guards1, items1, decors1 },
    { "CHAMINE ALTA", 4, 255, 26, 255, 10, 1, 2, 3, plats2, guards2, items2, decors2 },
    { "TELHADO LESTE", 4, 255, 12, 255, 6, 2, 2, 3, plats3, guards3, items3, decors3 },
    { "TORRE LESTE", 4, 255, 26, 6, 6, 2, 1, 3, plats4, guards4, items4, decors4 },
    { "OBSERVATORIO", 5, 255, 21, 255, 7, 1, 2, 3, plats5, guards5, items5, decors5 },
    { "MIRANTE", 4, 255, 21, 255, 9, 2, 2, 3, plats6, guards6, items6, decors6 },
    { "CAIXA DE AGUA", 5, 255, 12, 255, 5, 1, 1, 3, plats7, guards7, items7, decors7 },
    { "QUARTO PRINCIPAL", 0, 5, 12, 25, 8, 1, 1, 3, plats8, guards8, items8, decors8 },
    { "BANHEIRO", 1, 23, 13, 255, 5, 3, 2, 3, plats9, guards9, items9, decors9 },
    { "QUARTO DE HOSPEDES", 0, 10, 26, 255, 9, 1, 1, 3, plats10, guards10, items10, decors10 },
    { "BIBLIOTECA", 2, 16, 3, 255, 6, 1, 2, 3, plats11, guards11, items11, decors11 },
    { "SALA DE MUSICA", 3, 5, 17, 15, 7, 2, 2, 3, plats12, guards12, items12, decors12 },
    { "GALERIA DE QUADROS", 2, 23, 3, 255, 6, 1, 1, 3, plats13, guards13, items13, decors13 },
    { "QUARTO DAS CRIANCAS", 0, 10, 26, 255, 10, 2, 2, 3, plats14, guards14, items14, decors14 },
    { "SOTAO DE BRINQUEDOS", 3, 16, 26, 255, 5, 2, 2, 3, plats15, guards15, items15, decors15 },
    { "HALL SUPERIOR", 2, 5, 17, 6, 6, 1, 1, 3, plats16, guards16, items16, decors16 },
    { "ESCADARIA", 2, 23, 8, 255, 6, 1, 2, 3, plats17, guards17, items17, decors17 },
    { "SALA DE JANTAR", 3, 10, 3, 255, 10, 2, 2, 3, plats18, guards18, items18, decors18 },
    { "COZINHA", 3, 16, 8, 255, 6, 2, 1, 3, plats19, guards19, items19, decors19 },
    { "DESPENSA", 3, 5, 21, 25, 7, 1, 2, 3, plats20, guards20, items20, decors20 },
    { "LAVANDERIA", 1, 23, 8, 255, 5, 2, 2, 3, plats21, guards21, items21, decors21 },
    { "SALA DE JOGOS", 3, 10, 26, 255, 9, 1, 1, 3, plats22, guards22, items22, decors22 },
    { "ESTUDIO", 2, 16, 26, 255, 7, 1, 2, 3, plats23, guards23, items23, decors23 },
    { "HALL DE ENTRADA", 2, 5, 12, 6, 6, 3, 2, 3, plats24, guards24, items24, decors24 },
    { "SALA DE ESTAR", 0, 23, 8, 255, 5, 1, 1, 3, plats25, guards25, items25, decors25 },
    { "SALA DE TV", 0, 10, 3, 255, 11, 1, 2, 3, plats26, guards26, items26, decors26 },
    { "GARAGEM", 6, 16, 8, 255, 5, 2, 2, 3, plats27, guards27, items27, decors27 },
    { "OFICINA", 6, 5, 12, 25, 7, 1, 1, 3, plats28, guards28, items28, decors28 },
    { "JARDIM DE INVERNO", 7, 23, 13, 255, 6, 2, 2, 3, plats29, guards29, items29, decors29 },
    { "PISCINA COBERTA", 1, 10, 26, 255, 9, 2, 2, 3, plats30, guards30, items30, decors30 },
    { "SAUNA", 1, 16, 8, 255, 5, 1, 1, 3, plats31, guards31, items31, decors31 },
    { "ADEGA", 6, 5, 255, 15, 7, 1, 2, 3, plats32, guards32, items32, decors32 },
    { "PORAO OESTE", 6, 23, 255, 255, 7, 2, 2, 3, plats33, guards33, items33, decors33 },
    { "FORNALHA", 6, 10, 255, 255, 9, 2, 1, 3, plats34, guards34, items34, decors34 },
    { "TUNEL DE SERVICO", 6, 16, 255, 255, 6, 1, 2, 3, plats35, guards35, items35, decors35 },
    { "CISTERNA", 1, 5, 255, 15, 6, 2, 2, 3, plats36, guards36, items36, decors36 },
    { "MINA VELHA", 6, 23, 255, 255, 5, 1, 1, 3, plats37, guards37, items37, decors37 },
    { "GRUTA", 6, 10, 255, 255, 11, 1, 2, 3, plats38, guards38, items38, decors38 },
    { "CAMARA DO TESOURO", 5, 16, 255, 255, 5, 3, 2, 3, plats39, guards39, items39, decors39 },
};
