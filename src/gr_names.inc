// ---------- names: towns, stores and roads, joined from plain school-safe parts. Every join was checked against a list of words to avoid.
// Included by groderoad.c after gr_world.inc.
static const char *const NM_A[82] = {"Maple", "Cedar", "Pine", "Oak", "Elm", "Willow", "Birch", "Aspen", "Spring", "Green", "Fair", "Clear", "Bright", "Brook", "Glen", "River", "Lake", "Stone", "Mill", "Bridge", "Hill", "Rose", "Lily", "Fern", "Clover", "Golden", "Silver", "Copper", "Red", "Blue", "White", "North", "South", "East", "West", "Center", "Harbor", "Rock", "Sand", "Sun", "Star", "Moon", "Cotton", "Wheat", "Apple", "Cherry", "Plum", "Bell", "Fox", "Deer", "Elk", "Eagle", "Hawk", "Wren", "Robin", "Lark", "Dove", "Meadow", "Summer", "Autumn", "Winter", "Pleasant", "Grand", "Long", "High", "Cloud", "Rain", "Snow", "Pebble", "Amber", "Laurel", "Holly", "Ivy", "Juniper", "Hazel", "Orchard", "Prairie", "Canyon", "Mesa", "Coral", "Tide", "Bay"};
static const char *const NM_B[24] = {"ville", "field", "ton", "ford", "wood", "dale", "brook", "ridge", "port", "haven", "view", "burg", "crest", "vale", "land", "mont", "bury", "stead", "worth", "wick", "more", "side", "gate", "grove"};
static const char *const NM_SUR[32] = {"Miller", "Baker", "Carter", "Porter", "Fisher", "Cooper", "Parker", "Turner", "Walker", "Mason", "Fletcher", "Harper", "Tanner", "Sawyer", "Weaver", "Hayes", "Bennett", "Brooks", "Hollis", "Morgan", "Reed", "Grant", "Lane", "Ellis", "Foster", "Hale", "Shaw", "Webb", "Nash", "Quinn", "Rowe", "Abbott"};
static const char *const NM_ADJ[16] = {"Golden", "Silver", "Old", "Red", "Blue", "Green", "Lucky", "Sunny", "Little", "Big", "Happy", "Corner", "Friendly", "Rusty", "Shiny", "Busy"};
static const char *const NM_NOUN[22] = {"Oak", "Pine", "Barn", "Mill", "Bridge", "Lantern", "Anchor", "Acorn", "Horseshoe", "Wagon", "Compass", "Kettle", "Bell", "Star", "Moon", "Cactus", "Shell", "Fox", "Owl", "Rooster", "Teapot", "Pinecone"};
static const char *const NM_ROAD[60] = {"Maple", "Cedar", "Oak", "Elm", "Willow", "Birch", "Aspen", "Chestnut", "Walnut", "Hickory", "Spruce", "Magnolia", "Poplar", "Sycamore", "Juniper", "Laurel", "Holly", "Cherry", "Peach", "Orchard", "Meadow", "Valley", "River", "Lake", "Hill", "Park", "Ridge", "Forest", "Spring", "Sunset", "Sunrise", "Mill", "Bridge", "Church", "Market", "School", "Station", "Harbor", "Canyon", "Prairie", "Garden", "Center", "Main", "Union", "Liberty", "Pioneer", "Summit", "Highland", "Lakeview", "Fairview", "Riverside", "Woodland", "Greenway", "Bayview", "Clearwater", "Stonegate", "Foxrun", "Brookside", "Mapleton", "Cedarwood"};
static const char *const NM_RT[5] = {"Road", "Avenue", "Boulevard", "Way", "Parkway"};
static const char *const NM_ST[6] = {"Street", "Drive", "Lane", "Place", "Court", "Terrace"};
static const char *const NM_ZS[ZN_N][5] = {{"City", "Heights", "Park", "Square", "Center"}, {"Peak", "Summit", "Pass", "Falls", "Springs"}, {"Bay", "Harbor", "Shores", "Cove", "Beach"}, {"Acres", "Meadows", "Corners", "Crossing", "Junction"}, {"Wells", "Sands", "Mesa", "Junction", "Springs"}, {"Hollow", "Grove", "Glen", "Creek", "Falls"}, {"Hollow", "Grove", "Glen", "Creek", "Crossing"}, {"Plains", "Wells", "Crossing", "Springs", "Junction"}};
static const char *const NM_KIND[ZN_N][6] = {{"Market", "Emporium", "Goods", "Exchange", "Supply Co", "Trading Co"}, {"Outfitters", "Trading Post", "Supply", "General Store", "Outfitters", "Trading Post"}, {"Surf Shop", "Seaside Market", "Beach Shop", "Bait and Tackle", "Surf Shop", "Seaside Market"}, {"General Store", "Feed and Supply", "Farm Market", "Country Store", "General Store", "Feed and Supply"}, {"Trading Post", "Mercantile", "Supply", "General Store", "Trading Post", "Mercantile"}, {"Trading Post", "Lodge Store", "Outfitters", "General Store", "Trading Post", "Lodge Store"}, {"Country Store", "Mercantile", "Market", "Emporium", "Country Store", "Mercantile"}, {"Trading Post", "Market", "Exchange", "Supply", "Trading Post", "Market"}};
#define NM_N(a) ((uint32_t)(sizeof(a) / sizeof((a)[0])))
static char *nm_buf(void) { static char b[8][40]; static int i; i = (i + 1) & 7; return b[i]; }   // a few names can be in use at once
static uint32_t nm_hash(float x, float z, uint32_t salt) { return hash3((uint32_t)(int32_t)lrintf(x), (uint32_t)(int32_t)lrintf(z), wseed * 31u + salt); }
// The town around a store, from the store's place. Half are one word like Maplewood, half have a word from their kind of land, like Cedar Falls.
static bool store_nearest(float x, float z, Site *out);
// The home town: the town of the store nearest where the world began. Its name always carries a little house sign, so it is easy to remember.
static char home_nm[40];
static uint32_t home_seed;
static bool home_busy;
static const char *town_name(float x, float z);
static void home_find(void) {
    if (home_busy || home_seed == wseed) return;
    home_busy = true; home_seed = wseed; home_nm[0] = 0;
    Site s;
    if (store_nearest(ns_x(0, 0), 0, &s)) snprintf(home_nm, sizeof home_nm, "%s", town_name(s.x, s.z));
    home_busy = false;
}
static const char *town_name(float x, float z) {
    home_find();
    uint32_t h = nm_hash(x, z, 101u);
    int zn = zone_at(x, z);
    char *b = nm_buf();
    const char *a = NM_A[h % NM_N(NM_A)], *s = NM_B[(h >> 8) % NM_N(NM_B)];
    switch ((h >> 16) % 4) {
    case 0: case 1: snprintf(b, 40, "%s%s", a, s); break;
    case 2: snprintf(b, 40, "%s %s", a, NM_ZS[zn][(h >> 20) % 5]); break;
    default: snprintf(b, 40, "%s%s %s", a, s, NM_ZS[zn][(h >> 20) % 5]); if (strlen(b) > 16) snprintf(b, 40, "%s%s", a, s); break;   // kept short enough for the price list
    }
    if (!home_busy && home_nm[0] && !strcmp(b, home_nm) && strlen(b) < 37) strcat(b, " \x7f");   // the house sign
    return b;
}
// A store's own name: its town's, a family's, or a picture word, with the kind of shop its land has.
static const char *store_name(float x, float z) {
    uint32_t h = nm_hash(x, z, 202u);
    int zn = zone_at(x, z);
    char *b = nm_buf();
    const char *k = NM_KIND[zn][(h >> 4) % 6];
    switch (h % 10) {
    case 0: case 1: case 2: case 3: { const char *t = town_name(x, z); char tw[24]; snprintf(tw, sizeof tw, "%s", t); char *sp = strchr(tw, ' '); if (sp) *sp = 0; snprintf(b, 40, "%s %s", tw, k); break; }
    case 4: case 5: case 6: snprintf(b, 40, "%s's %s", NM_SUR[(h >> 9) % NM_N(NM_SUR)], k); break;
    case 7: case 8: snprintf(b, 40, "%s %s %s", NM_ADJ[(h >> 9) % NM_N(NM_ADJ)], NM_NOUN[(h >> 14) % NM_N(NM_NOUN)], k); break;
    default: snprintf(b, 40, "The %s %s", NM_ADJ[(h >> 9) % NM_N(NM_ADJ)], k); break;
    }
    return b;
}
// Each road has a name. Main roads north to south are Roads and Avenues, every highway a numbered Highway, east to west are Streets and Drives.
// City side streets are numbered avenues one way and named streets the other.
static const char *road_name(int axis, int idx) {
    uint32_t h = hash3((uint32_t)axis * 977u + 13u, (uint32_t)idx, wseed * 7u + 303u);
    char *b = nm_buf();
    if (axis == 0 && road_is_hwy(0, idx)) snprintf(b, 40, "Highway %d", 10 + (int)(h % 89));
    else if (axis == 0) snprintf(b, 40, "%s %s", NM_ROAD[h % NM_N(NM_ROAD)], NM_RT[(h >> 8) % NM_N(NM_RT)]);
    else if (axis == 1) snprintf(b, 40, "%s %s", NM_ROAD[h % NM_N(NM_ROAD)], NM_ST[(h >> 8) % NM_N(NM_ST)]);
    else if (axis == 2) { int n = (idx % 40 + 40) % 40 + 1; snprintf(b, 40, "%d%s Avenue", n, n % 10 == 1 && n != 11 ? "st" : n % 10 == 2 && n != 12 ? "nd" : n % 10 == 3 && n != 13 ? "rd" : "th"); }
    else if (axis == 3) snprintf(b, 40, "%s Street", NM_ROAD[h % NM_N(NM_ROAD)]);
    else {   // a beltway is named for its city, the same all the way round
        const XCity *c = xr_city(idx);
        if ((idx & 7) < 4) snprintf(b, 40, "%.28s Beltway", town_name(c->ix * BCELL, c->iz * BCELL));
        else snprintf(b, 40, "%s Parkway", NM_ROAD[h % NM_N(NM_ROAD)]);
    }
    return b;
}
