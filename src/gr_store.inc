// ---------- stores: a catalog of what was made around each store, to buy, sell and collect. Included by groderoad.c.
typedef struct { uint8_t cat, type, var, zone, look; float ox, oz; char name[28]; uint8_t paint, rim, pat, patc, lights; uint32_t uid, tex; int32_t paid; bool ret; uint8_t rare, gone; } Item;   // ox oz: the store it came from. A car keeps its paint and wheels (0 its own, else 1 more than the choice), pattern, pattern color and lights. uid: the traffic vehicle it is, while for sale. tex: the texture seed of that vehicle, kept once bought. paid: what it was bought for, 0 not known. ret: bought on this visit, so it can go back for what was paid
enum { CT_CARS, CT_ANIMALS, CT_BUILDINGS, CT_ASSORTED, CT_N };
static const char *const CT_NAME[CT_N] = {"Cars", "Animals", "Buildings", "Assorted"};
#define IT_CAR 200   // item types from here up are vehicle kinds
static const char *const VK_NAME[V_KINDS] = {"Sedan", "Hatchback", "Wagon", "Pickup", "Van", "Box Truck", "RV", "Bus", "Sports Car", "SUV", "Coupe", "Off Roader", "Bubble Car", "Limo", "Ice Cream Truck", "Tow Truck", "Classic", "Police Car", "Ambulance", "Fire Engine", "Rescue Truck"};
// how each kind drives when it is yours: top speed in meters a second, pull, grip
static const float VK_PERF[V_KINDS][3] = {{52, 8.5f, 7.5f}, {48, 8.5f, 7.8f}, {50, 8, 7.4f}, {48, 8, 7}, {44, 7, 6.8f}, {38, 5.5f, 6.2f}, {36, 5, 6}, {34, 4.8f, 6}, {70, 11.5f, 8.5f}, {50, 8, 7.2f}, {62, 10, 8.2f},
    {46, 8.5f, 7.4f}, {40, 7.5f, 7.5f}, {50, 7, 7}, {36, 5.5f, 6.4f}, {42, 6.5f, 6.6f}, {54, 8, 7}, {66, 10.5f, 8.2f}, {46, 7, 6.8f}, {40, 5.5f, 6.4f}, {56, 9, 7.6f}};
static const int16_t VK_VAL[V_KINDS] = {2200, 1800, 2400, 2800, 3000, 4200, 5200, 6000, 7500, 3200, 4200, 3400, 1500, 6500, 4800, 4400, 5800, 5600, 6400, 9000, 5800};
static const char *const TY_NAME[P_COUNT] = {
    [P_PINE] = "Pine Tree", [P_TREE] = "Tree", [P_PALM] = "Palm Tree", [P_CACTUS] = "Cactus", [P_ROCK] = "Rock", [P_BOULDER] = "Boulder", [P_MESA] = "Mesa",
    [P_BLDG] = "Building", [P_HOUSE] = "House", [P_BARN] = "Barn", [P_SILO] = "Silo", [P_HAY] = "Hay Bale", [P_FENCE] = "Fence", [P_SIGN] = "Road Sign",
    [P_POLE] = "Power Pole", [P_LAMP] = "Street Lamp", [P_BOARD] = "Billboard", [P_PUMP] = "Gas Pump", [P_FUEL] = "Fuel Tank", [P_WTOWER] = "Water Tower",
    [P_UMBR] = "Beach Umbrella", [P_LIFEG] = "Lifeguard Tower", [P_SHACK] = "Beach Shack", [P_CABIN] = "Cabin", [P_LOGS] = "Log Pile", [P_DERRICK] = "Oil Derrick",
    [P_MAILBOX] = "Mailbox", [P_HYDRANT] = "Fire Hydrant", [P_CONE] = "Traffic Cone", [P_BARREL] = "Barrel", [P_RANGER] = "Ranger Tower", [P_PARKBOAT] = "Boat",
    [P_BUSSTOP] = "Bus Stop", [P_WINDMILL] = "Windmill", [P_TUMBLE] = "Tumbleweed", [P_RAMP] = "Ramp", [P_BIRCH] = "Birch Tree", [P_AUTUMN] = "Autumn Tree",
    [P_YUCCA] = "Yucca", [P_JOSHUA] = "Joshua Tree", [P_GARAGE] = "Parking Garage", [P_COW] = "Cow", [P_SHEEP] = "Sheep", [P_HORSE] = "Horse", [P_GOAT] = "Goat",
    [P_PIG] = "Pig", [P_DEER] = "Deer", [P_RABBIT] = "Rabbit", [P_DOG] = "Dog", [P_CAT] = "Cat", [P_LIZARD] = "Lizard", [P_OSTRICH] = "Ostrich", [P_CAMEL] = "Camel",
    [P_LLAMA] = "Llama", [P_BEAR] = "Bear", [P_ZEBRA] = "Zebra", [P_GIRAFFE] = "Giraffe", [P_ELEPHANT] = "Elephant", [P_FFENCE] = "Farm Fence", [P_ACACIA] = "Acacia Tree",
    [P_TLIGHT] = "Traffic Light", [P_FOUNTAIN] = "Fountain", [P_PLANTER] = "Planter", [P_DUMPSTER] = "Dumpster",
};
// old fashioned first names for the animals, one for each look of each kind
static const char *const OLD_NAME[48] = {"Mabel", "Edna", "Hazel", "Clara", "Opal", "Pearl", "Ruth", "Irma", "Agnes", "Bessie", "Dottie", "Florence", "Ida", "Lottie", "Myrtle", "Nellie",
    "Olive", "Winnie", "Wilbur", "Archie", "Barnaby", "Chester", "Clarence", "Elmer", "Ernest", "Felix", "Homer", "Horace", "Jasper", "Leopold", "Milton", "Otis",
    "Percy", "Rupert", "Stanley", "Walter", "Mortimer", "Cornelius", "Theodore", "Augustus", "Bertram", "Cyril", "Edmund", "Gilbert", "Herbert", "Ambrose", "Violet", "Mildred"};
static int item_cat(int t) {
    if (t >= IT_CAR) return CT_CARS;
    if (t >= P_COUNT || !TY_NAME[t]) return -1;   // prizes, birds, saucers, bridges and stores are not sold
    if (is_animal(t)) return CT_ANIMALS;
    switch (t) {
    case P_BLDG: case P_HOUSE: case P_BARN: case P_SILO: case P_WTOWER: case P_SHACK: case P_CABIN: case P_RANGER: case P_WINDMILL: case P_GARAGE: case P_DERRICK: case P_LIFEG: case P_BUSSTOP: case P_FUEL: return CT_BUILDINGS;
    default: return CT_ASSORTED;
    }
}
// the car shown and named for a car item: the same kind and look every time
static MPart car_parts[40];
static int car_n;
static void car_build(int kind, int var, int look) {
    uint32_t keep = rng; int ks = cur_sch;
    rng = hash3((uint32_t)kind, (uint32_t)var, 7771u) | 1u; cur_sch = var % NSCH;
    Dims d;
    mset(car_parts, 40);
    veh_look = (uint8_t)look;
    build_vehicle(kind, &d);
    veh_look = 0;
    car_n = cmn;
    rng = keep; cur_sch = ks;
}
static float item_sizef(const Item *it) {
    if (it->type >= IT_CAR || !lib_nv[it->type]) return 1;
    float a = 0;
    int nb = lib_free0[it->type] ? lib_free0[it->type] : lib_nv[it->type];   // measured against the built looks, so their sizes and prices never change
    for (int v = 0; v < nb; v++) a += lib[it->type][v].hgt + lib[it->type][v].rad;
    a /= nb;
    const Model *m = &lib[it->type][it->var % lib_nv[it->type]];
    return a > 0 ? (m->hgt + m->rad) / a : 1;
}
static const char *size_word(float f) { return f < 0.8f ? "Tiny" : f < 0.93f ? "Little" : f < 1.08f ? "" : f < 1.22f ? "Big" : "Giant"; }
static const char *color_word(rgb_t c) {   // the nearest paint name
    int bi = 0, bd = 1 << 30;
    for (int i = 0; i < 24; i++) { int dr = CR(c) - CR(PAINT[i]), dg = CG(c) - CG(PAINT[i]), db = CB(c) - CB(PAINT[i]), d = dr * dr + dg * dg + db * db; if (d < bd) { bd = d; bi = i; } }
    return PAINT_NAME[bi];
}
static int item_value(const Item *it) {   // its price in a store of its own zone
    float v;
    if (it->type >= IT_CAR) v = VK_VAL[(it->type - IT_CAR) % V_KINDS] * (0.9f + (it->var % 5) * 0.05f);
    else {
        float h = PT[it->type].hgt, f = item_sizef(it);
        int c = item_cat(it->type);
        v = c == CT_ANIMALS ? 120 + h * 140 : c == CT_BUILDINGS ? 700 + h * 160 : 15 + h * 30;
        v *= 0.55f + 0.45f * f * f;
    }
    if (it->rare) v *= 3;   // a rare find is worth three times as much everywhere
    int r = v < 100 ? 5 : v < 1000 ? 10 : 50;
    return ((int)v + r - 1) / r * r;
}
static const char *animal_name(const Item *it) { return ANAME[hash3(it->type * 256u + it->var, (uint32_t)(int32_t)rintf(it->ox), (uint32_t)(int32_t)rintf(it->oz)) % NANAME]; }   // each store has its own animals, so the same look has another name elsewhere
static void item_name(Item *it) {
    const char *sz = size_word(item_sizef(it));
    if (it->type >= IT_CAR) { car_build(it->type - IT_CAR, it->var, it->look); rgb_t bc = car_parts[0].col; int bn = -1; for (int i = 0; i < car_n; i++) { if (car_parts[i].role == 1) { bc = car_parts[i].col; bn = 1 << 30; break; } } if (it->look && bn < (1 << 30)) { int k = (it->type - IT_CAR) % V_KINDS; if (car_free_n[k]) { const CarFree *cf = &car_free[k][(it->look - 1) % car_free_n[k]]; for (int j = 0; j < cf->n; j++) if (cf->p[j].role == 1) for (int i = 0; i < car_n; i++) if (car_parts[i].m == cf->p[j].m) bc = car_parts[i].col; } } /* a free look in its own colors is named by its biggest part */ snprintf(it->name, sizeof it->name, "%s %s", color_word(bc), VK_NAME[(it->type - IT_CAR) % V_KINDS]); }
    else if (is_animal(it->type)) snprintf(it->name, sizeof it->name, "%s the %s%s%s", animal_name(it), sz, sz[0] ? " " : "", TY_NAME[it->type]);
    else {
        const Model *m = &lib[it->type][it->var % (lib_nv[it->type] ? lib_nv[it->type] : 1)];
        rgb_t c = m->n ? m->p[0].col : 0;
        for (int i = 0; i < m->n; i++) if (m->p[i].role) { c = m->p[i].col; break; }
        snprintf(it->name, sizeof it->name, "%s%s%s %s", sz, sz[0] ? " " : "", color_word(c), TY_NAME[it->type]);
    }
}
// Each store's own trade, made from its place so it never changes: one kind of thing it sells cheap, and one kind of town
// whose things it pays extra for. Plus a trend that changes each week: one kind of thing it pays more or less for that week.
typedef struct { int cheap_cat, cheap_pct, fan_zone, fan_pct, wk_cat, wk_pct; } Trade;
static Trade trade_of(const Site *st, int day) {
    Trade t;
    uint32_t h = hash3(st->key, wseed, 0x7A0Eu), w = hash3(st->key, (uint32_t)(day / 7), wseed + 0x3EEu);
    t.cheap_cat = (int)(h % CT_N); t.cheap_pct = eco_pct(10 + (int)((h >> 4) % 4) * 5);
    t.fan_zone = (int)((h >> 8) % ZN_N); if (t.fan_zone == st->zone) t.fan_zone = (t.fan_zone + 3) % ZN_N;
    t.fan_pct = eco_pct(20 + (int)((h >> 12) % 3) * 10);
    t.wk_cat = (int)(w % CT_N); t.wk_pct = eco_pct(15 + (int)((w >> 6) % 3) * 5) * ((w >> 4) % 2 ? 1 : -1);
    return t;
}
// Price trends: each kind of thing at each store drifts up for a while, then turns and drifts back down, so a week of prices
// shows where it is heading. Made from the store, the kind and the day, so any past day can be priced again.
static float trend_mul(const Site *st, int type, int day) {
    uint32_t h = hash3(st->key, (uint32_t)type, wseed + 0x7E4Du);
    float P = 12 + (h % 21), A = 0.10f + ((h >> 5) % 16) * 0.01f, ph = ((h >> 9) % 628) * 0.01f, ph2 = ((h >> 19) % 628) * 0.01f;
    return 1 + (A * sinf(6.2832f * day / P + ph) + 0.05f * sinf(6.2832f * day / (P * 2.7f) + ph2)) * (0.4f + 0.6f * eco()->spec);
}
// what a store pays: more for things from far off, more again from another zone, and its own liking for one kind of town
static int sell_price_d(const Item *it, const Site *st, int day);
static int sell_price(const Item *it, const Site *st) { return sell_price_d(it, st, t_day); }
static int sell_price_d(const Item *it, const Site *st, int day) {
    float km = sqrtf((it->ox - st->x) * (it->ox - st->x) + (it->oz - st->z) * (it->oz - st->z)) / 1000;
    Trade tr = trade_of(st, 0);
    const Eco *ec = eco();
    float k = ec->pay * (1 + fminf(ec->km_max, km * ec->km)) * (it->zone != st->zone ? ec->zone : 1) * (it->zone == tr.fan_zone ? 1 + tr.fan_pct / 100.0f : 1);
    int v = (int)(item_value(it) * k * trend_mul(st, it->type, day));
    return v / 5 * 5;
}

static void blob_save(const char *name, const char *txt);
static char *blob_load(const char *name);
static void gold_frame(int x0, int y0, int x1, int y1);
// ---------- town events: on some days a store has a show that pays more, a sale that sells for less, or a slow day
enum { EV_NONE, EV_SHOW, EV_SALE, EV_SLOW, EV_WANT };   // EV_WANT: a Wanted order, cat holds the kind plus 4 times the kind of town it must come from
typedef struct { int kind, cat, pct; } TownEv;
static TownEv town_ev(const Site *st, int day) {
    TownEv e = {EV_NONE, 0, 0};
    uint32_t h = hash3(st->key, (uint32_t)day, wseed + 77);
    if (h % 100 >= 35) return e;   // most days nothing happens
    e.cat = (int)((h >> 8) % CT_N);
    int r = (int)((h >> 12) % 10);
    if (r < 5) { e.kind = EV_SHOW; e.pct = eco_pct(30 + (int)((h >> 16) % 5) * 10); }
    else if (r < 8) { e.kind = EV_SALE; e.pct = eco_pct(20 + (int)((h >> 16) % 3) * 5); }
    else { e.kind = EV_SLOW; e.pct = eco_pct(20 + (int)((h >> 16) % 2) * 10); }
    return e;
}
static const char *const EV_SHOW_NAME[CT_N] = {"Car Show", "Animal Fair", "Building Boom", "Swap Meet"};
static const char *const EV_SALE_NAME[CT_N] = {"Car Sale", "Animal Sale", "Building Sale", "Clearance Sale"};
static const char *const CT_ONE[CT_N] = {"Cars", "Animals", "Buildings", "Things"};
static void ev_text(TownEv e, char *b, size_t n) {
    if (e.kind == EV_SHOW) snprintf(b, n, "%s, %s Pay %d%% More", EV_SHOW_NAME[e.cat], CT_ONE[e.cat], e.pct);
    else if (e.kind == EV_SALE) snprintf(b, n, "%s, %s %d%% Off", EV_SALE_NAME[e.cat], CT_ONE[e.cat], e.pct);
    else if (e.kind == EV_SLOW) snprintf(b, n, "Slow Day, %s Pay %d%% Less", CT_ONE[e.cat], e.pct);
    else if (e.kind == EV_WANT) snprintf(b, n, "Wanted, %s %s Pay %d%% More", ZONE_NAME[(e.cat >> 2) % ZN_N], CT_ONE[e.cat & 3], e.pct);
    else b[0] = 0;
}
static int round_price(float v) { int r = v < 100 ? 5 : v < 1000 ? 10 : 50; return ((int)v + r - 1) / r * r; }
// The market: what you buy up and sell off moves prices at that store. Each thing of a kind bought there puts its price up,
// each one sold puts what it pays down, by how much is up and down in Economy. Both fade by a third each day, so a store is back to normal in about a week.
#define MK_N 96
typedef struct { uint32_t key; int16_t type, day; float sold, bought; } Mkt;
static Mkt mk[MK_N];
static int mk_n;
static bool mk_loaded;
static uint32_t mk_seed;
static void blob_save(const char *name, const char *txt);
static char *blob_load(const char *name);
static float mk_fade(int days) { float f = 1; for (int i = 0; i < days && i < 20; i++) f *= 0.66f; return f; }
static void mk_load(void) {
    if (mk_loaded && mk_seed == (uint32_t)wseed) return;
    mk_loaded = true; mk_seed = (uint32_t)wseed; mk_n = 0;
    char *b = blob_load("market");
    if (!b) return;
    unsigned sd = 0; char *line = strtok(b, "\n");
    if (line && sscanf(line, "seed %u", &sd) == 1 && sd == (unsigned)wseed)
        for (line = strtok(NULL, "\n"); line && mk_n < MK_N; line = strtok(NULL, "\n")) {
            unsigned k; int t, d; float so, bo;
            if (sscanf(line, "%u %d %d %f %f", &k, &t, &d, &so, &bo) != 5 || t < 0 || t > 30000 || d < 0 || !isfinite(so) || !isfinite(bo) || so < 0 || bo < 0 || so > 999 || bo > 999) continue;
            mk[mk_n++] = (Mkt){k, (int16_t)t, (int16_t)d, so, bo};
        }
    free(b);
}
static void mk_save(void) {
    char *b = malloc(MK_N * 48 + 32); if (!b) return;
    int o = snprintf(b, 32, "seed %u\n", (unsigned)wseed);
    for (int i = 0; i < mk_n; i++) o += snprintf(b + o, 48, "%u %d %d %.2f %.2f\n", (unsigned)mk[i].key, mk[i].type, mk[i].day, mk[i].sold, mk[i].bought);
    blob_save("market", b); free(b);
}
// Prices stay as they were on the way in for the whole visit, mk_held from store_open to store_close. What you trade is counted in mk and shows next visit.
static Mkt mk_then[MK_N]; static int mk_thenn; static bool mk_held;
static void list_hold(void) { mk_load(); memcpy(mk_then, mk, sizeof mk); mk_thenn = mk_n; }
static const Mkt *mk_find(const Site *st, int type) { mk_load(); if (mk_held) { for (int i = 0; i < mk_thenn; i++) if (mk_then[i].key == st->key && mk_then[i].type == type) return &mk_then[i]; return NULL; } for (int i = 0; i < mk_n; i++) if (mk[i].key == st->key && mk[i].type == type) return &mk[i]; return NULL; }
static void mk_add(const Site *st, int type, float dsold, float dbought) {   // counts faded to today first
    mk_load();
    Mkt *m = NULL;
    for (int i = 0; i < mk_n; i++) if (mk[i].key == st->key && mk[i].type == type) m = &mk[i];
    if (!m) {
        if (mk_n == MK_N) { int w = 0; for (int i = 1; i < mk_n; i++) if (mk[i].day < mk[w].day) w = i; mk[w] = mk[--mk_n]; }   // the oldest makes room
        m = &mk[mk_n++]; *m = (Mkt){st->key, (int16_t)type, (int16_t)t_day, 0, 0};
    }
    float f = mk_fade(t_day - m->day);
    m->sold = fmaxf(0, m->sold * f + dsold); m->bought = fmaxf(0, m->bought * f + dbought); m->day = (int16_t)t_day;
    mk_save();
}
static float mk_buy_mul(const Site *st, int type) { const Mkt *m = mk_find(st, type); return m ? 1 + eco()->up * fminf(10, m->bought * mk_fade(t_day - m->day)) : 1; }
static float mk_sell_mul(const Site *st, int type) { const Mkt *m = mk_find(st, type); return m ? 1 / (1 + eco()->down * fminf(12, m->sold * mk_fade(t_day - m->day))) : 1; }
static int buy_at(const Item *it, const Site *st, int day) {   // what this store asks on that day
    TownEv e = town_ev(st, day);
    float v = (float)item_value(it) * trend_mul(st, it->type, day);
    if (e.kind == EV_SALE && e.cat == it->cat) v *= 1 - e.pct / 100.0f;
    { Trade tr = trade_of(st, day); if (tr.cheap_cat == it->cat) v *= 1 - tr.cheap_pct / 100.0f; }   // the kind it always sells cheap
    if (day == t_day) v *= mk_buy_mul(st, it->type);   // bought up here lately
    return round_price(v);
}
// Wanted: some stores want one kind of thing from one kind of town for three days, and pay more for it. Nearby stores tell of it.
static bool wanted_at(const Site *st, int day, int *cat, int *zone, int *pct) {
    uint32_t h = hash3(st->key, (uint32_t)(day / 3), wseed + 0x3A7Eu);
    if (h % 3) return false;
    *cat = (int)((h >> 4) % CT_N);
    *zone = (int)((h >> 8) % ZN_N);
    if (*zone == st->zone) *zone = (*zone + 1) % ZN_N;   // always from another kind of town
    *pct = eco_pct(50 + (int)((h >> 12) % 6) * 10);
    return true;
}
static int sell_at(const Item *it, const Site *st, int day) {   // what this store pays on that day
    TownEv e = town_ev(st, day);
    float v = (float)sell_price_d(it, st, day);
    { int wc, wz, wp; if (wanted_at(st, day, &wc, &wz, &wp) && wc == it->cat && wz == it->zone) v *= 1 + wp / 100.0f; }
    { Trade tr = trade_of(st, day); if (tr.wk_cat == it->cat) v *= 1 + tr.wk_pct / 100.0f; }   // this week's trend
    if (e.cat == it->cat) { if (e.kind == EV_SHOW) v *= 1 + e.pct / 100.0f; else if (e.kind == EV_SLOW) v *= 1 - e.pct / 100.0f; }
    if (day == t_day) v *= mk_sell_mul(st, it->type);   // sold off here lately
    return (int)v / 5 * 5;
}

// ---------- the trade ledger: every sale of something bought, best and worst
static int lg_n, lg_total, lg_best, lg_worst;
static char lg_best_nm[28], lg_worst_nm[28];
static bool lg_loaded;
static void lg_load(void) {
    if (lg_loaded) return;
    lg_loaded = true;
    char *s = blob_load("ledger");
    if (!s) return;
    char *l2 = strchr(s, '\n'), *l3 = l2 ? strchr(l2 + 1, '\n') : NULL;
    sscanf(s, "%d %d %d %d", &lg_n, &lg_total, &lg_best, &lg_worst);
    if (l2) { char *e = l3 ? l3 : l2 + strlen(l2); snprintf(lg_best_nm, sizeof lg_best_nm, "%.*s", (int)(e - l2 - 1), l2 + 1); }
    if (l3) { char *e = strchr(l3 + 1, '\n'); snprintf(lg_worst_nm, sizeof lg_worst_nm, "%.*s", e ? (int)(e - l3 - 1) : (int)strlen(l3 + 1), l3 + 1); }
    free(s);
}
static void lg_add(const char *name, int gain) {
    lg_load();
    lg_n++; lg_total += gain;
    if (lg_n == 1 || gain > lg_best) { lg_best = gain; snprintf(lg_best_nm, sizeof lg_best_nm, "%s", name); }
    if (lg_n == 1 || gain < lg_worst) { lg_worst = gain; snprintf(lg_worst_nm, sizeof lg_worst_nm, "%s", name); }
    char b[160];
    snprintf(b, sizeof b, "%d %d %d %d\n%s\n%s\n", lg_n, lg_total, lg_best, lg_worst, lg_best_nm, lg_worst_nm);
    blob_save("ledger", b);
}

// ---------- the player's collection, kept between visits
#define NCOLL 400
static Item coll[NCOLL];
static int ncoll;
static size_t item_line(char *b, size_t cap, const Item *it) {   // one line of the saved collection, a car's changes between tildes
    char pd[16] = "";
    if (it->paid > 0) snprintf(pd, sizeof pd, " $%d", (int)it->paid);   // what it was bought for
    if (it->rare) strncat(pd, " ^", sizeof pd - strlen(pd) - 1);   // a rare find
    if (it->type >= IT_CAR && it->look) return (size_t)snprintf(b, cap, "%d %d %d %d %.0f %.0f%s ~%d,%d,%d,%d,%d,%u,%d~ %s\n", it->cat, it->type, it->var, it->zone, it->ox, it->oz, pd, it->paint, it->rim, it->pat, it->patc, it->lights, (unsigned)it->tex, it->look, it->name);   // a free model look adds its number last
    if (it->type >= IT_CAR) return (size_t)snprintf(b, cap, "%d %d %d %d %.0f %.0f%s ~%d,%d,%d,%d,%d,%u~ %s\n", it->cat, it->type, it->var, it->zone, it->ox, it->oz, pd, it->paint, it->rim, it->pat, it->patc, it->lights, (unsigned)it->tex, it->name);
    return (size_t)snprintf(b, cap, "%d %d %d %d %.0f %.0f%s %s\n", it->cat, it->type, it->var, it->zone, it->ox, it->oz, pd, it->name);
}
static int drive_it = -1;   // the My Collection car being driven, -1 for the garage car, -2 for a store car from Saved Cars
static Item design_it;      // that store car. It is never in the collection, so it is never sold
static bool design_load(void);
static void design_save(void);
static void coll_save(void) {
    static char buf[NCOLL * 64];
    size_t o = 0;
    for (int i = 0; i < ncoll && o < sizeof buf - 80; i++) o += item_line(buf + o, sizeof buf - o, &coll[i]);
    buf[o] = 0;
    blob_save("items", buf);
}
static void coll_load(void) {
    ncoll = 0;
    char *s = blob_load("items");
    if (!s) return;
    for (char *line = strtok(s, "\n"); line && ncoll < NCOLL; line = strtok(NULL, "\n")) {
        Item it; int c, t, v, z, n = 0;
        memset(&it, 0, sizeof it);
        if (sscanf(line, "%d %d %d %d %f %f %n", &c, &t, &v, &z, &it.ox, &it.oz, &n) < 6 || n <= 0) continue;
        if (t < 0 || t > 255 || !isfinite(it.ox) || !isfinite(it.oz) || fabsf(it.ox) > 1e7f || fabsf(it.oz) > 1e7f) continue;   // nothing odd from a file gets in
        (void)c; it.type = (uint8_t)t; it.var = (uint8_t)v; it.zone = (uint8_t)(((z % ZN_N) + ZN_N) % ZN_N);
        if (line[n] == '$') { int pp, m = 0; if (sscanf(line + n, "$%d %n", &pp, &m) >= 1 && m > 0) { it.paid = pp; n += m; } }
        if (line[n] == '^') { it.rare = 1; n++; while (line[n] == ' ') n++; }
        if (line[n] == '~') { int a, b, c2, d, e, m = 0, lk = 0; unsigned tx = 0; if ((sscanf(line + n, "~%d,%d,%d,%d,%d,%u,%d~ %n", &a, &b, &c2, &d, &e, &tx, &lk, &m) >= 7 && m > 0) || (lk = 0, m = 0, sscanf(line + n, "~%d,%d,%d,%d,%d,%u~ %n", &a, &b, &c2, &d, &e, &tx, &m) >= 6 && m > 0) || (tx = 0, sscanf(line + n, "~%d,%d,%d,%d,%d~ %n", &a, &b, &c2, &d, &e, &m) >= 5 && m > 0)) { it.paint = (uint8_t)a; it.rim = (uint8_t)b; it.pat = (uint8_t)c2; it.patc = (uint8_t)d; it.lights = (uint8_t)e; it.tex = tx; it.look = (uint8_t)(lk > 0 && lk < 16 ? lk : 0); n += m; } }
        if (item_cat(it.type) < 0) continue;
        it.cat = (uint8_t)item_cat(it.type);   // the kind always follows the thing, never the file
        if (it.type < IT_CAR && !lib_nv[it.type]) continue;
        item_name(&it);   // the name always comes from the thing itself, never from the file, so no typed name ever shows
        if (is_animal(it.type)) {   // one bought before there were more names keeps the name it had
            const char *was = OLD_NAME[(it.var * 7 + it.type * 3) % 48], *f = line + n;
            if (!strncmp(f, "Rare ", 5)) f += 5;
            if (!strncmp(f, was, strlen(was)) && f[strlen(was)] == ' ') { const char *sz = size_word(item_sizef(&it)); snprintf(it.name, sizeof it.name, "%s the %s%s%s", was, sz, sz[0] ? " " : "", TY_NAME[it.type]); }
        }
        if (it.rare) { char nm[28]; snprintf(nm, sizeof nm, "Rare %s", it.name); snprintf(it.name, sizeof it.name, "%s", nm); }
        coll[ncoll++] = it;
    }
    free(s);
    { int d = settings_get("gr_drive", 0); drive_it = d < -1 || d > NCOLL ? -1 : d - 1; }
    if (drive_it < -1) drive_it = drive_it == -2 && design_load() ? -2 : -1;
    if (drive_it >= ncoll || (drive_it >= 0 && coll[drive_it].type < IT_CAR)) drive_it = -1;
}

// ---------- sets: a car, an animal, a building and a thing from one kind of town, and one thing from every kind of town
#define SET_PAY 300
#define SET_ALL_PAY 1000
static int set_have(int z) { int m = 0; for (int i = 0; i < ncoll; i++) if (coll[i].zone == z) m |= 1 << coll[i].cat; return m; }   // bit per kind of thing
static int set_towns(void) { int m = 0; for (int i = 0; i < ncoll; i++) m |= 1 << coll[i].zone; int n = 0; for (int z = 0; z < ZN_N; z++) n += (m >> z) & 1; return n; }
// Albums: every look of one kind, like every dog. Built looks always count, the free model looks only with Detail above Low,
// where they show in the world. Finishing an album pays $50 a look, at least $200, once.
static int album_looks(int t) { if (t >= IT_CAR || t >= P_COUNT || !lib_nv[t]) return 0; return detail_level() > 0 || !lib_free0[t] ? lib_nv[t] : lib_free0[t]; }
static int album_have(int t) {
    int n = 0, m = album_looks(t);
    for (int v = 0; v < m; v++) { bool got = false; for (int i = 0; i < ncoll && !got; i++) got = coll[i].type == t && coll[i].var == v; n += got; }
    return n;
}
static bool album_done(int t) { char k[12]; snprintf(k, sizeof k, "gr_alb%d", t / 31); return (settings_get(k, 0) >> (t % 31)) & 1; }
static void album_check(void) {
    char b[48], k[12];
    bool seen[P_COUNT] = {0};
    for (int i = 0; i < ncoll; i++) {
        int t = coll[i].type;
        if (t >= IT_CAR || t >= P_COUNT || seen[t]) continue;
        seen[t] = true;
        int m = album_looks(t);
        if (m < 2 || album_done(t) || album_have(t) < m) continue;
        snprintf(k, sizeof k, "gr_alb%d", t / 31); settings_set(k, settings_get(k, 0) | (1 << (t % 31)));
        int pay = m * 50 < 200 ? 200 : m * 50;
        coins += pay; settings_set("gr_coins", coins);
        snprintf(b, sizeof b, "%s Album Done, $%d Bonus", TY_NAME[t], pay); pop(b); msg2_t = 3;
    }
}
static void sets_check(void) {   // a set finished for the first time pays a bonus, and stays done
    album_check();
    int done = settings_get("gr_sets", 0);
    char b[48];
    for (int z = 0; z < ZN_N; z++) if (!(done & (1 << z)) && set_have(z) == (1 << CT_N) - 1) {
        done |= 1 << z; coins += SET_PAY;
        snprintf(b, sizeof b, "%s Set Done, $%d Bonus", ZONE_NAME[z], SET_PAY); pop(b); msg2_t = 3;
    }
    if (!(done & (1 << ZN_N)) && set_towns() == ZN_N) { done |= 1 << ZN_N; coins += SET_ALL_PAY; snprintf(b, sizeof b, "Every Town Set Done, $%d Bonus", SET_ALL_PAY); pop(b); msg2_t = 3; }
    settings_set("gr_sets", done); settings_set("gr_coins", coins);
}

// ---------- rare finds: some days a store has one rare thing, worth three times as much
static uint32_t rare_got[16];   // stores and days whose rare thing was bought

// ---------- confetti: a burst on each buy, sale and undo. Each burst picks one real thing from the library, a prize, an
// animal, a building or anything sold in the stores, and one pattern from the whole pattern library in one accent color.
// Every piece in the burst is that same thing in that same pattern, tumbling and fluttering down in front of the page.
#define CF_N 36
typedef struct { float x, y, vx, vy, a, va, fl, vf, s, life; } Conf;   // x y in screen pixels, s its size in pixels
static Conf cf[CF_N];
static int cf_n, cf_type, cf_var;
static uint8_t cf_tex;
static rgb_t cf_col;
static void confetti(void) {
    int pool[P_COUNT], np = 0;
    for (int t = 0; t < P_COUNT; t++) if (lib_nv[t] && (t == P_PRIZE || item_cat(t) >= 0)) pool[np++] = t;
    if (!np) return;
    cf_type = frand() < 0.4f && lib_nv[P_PRIZE] ? P_PRIZE : pool[(int)(frand() * np) % np];   // prizes often, they are the fanciest
    cf_var = (int)(frand() * lib_nv[cf_type]) % lib_nv[cf_type];
    cf_tex = (uint8_t)(1 + (int)(frand() * 57) % 57);   // patterns 1 to 57
    cf_col = TX_PAL[(int)(frand() * 16) & 15];
    float size = frange(5.5f, 8.5f) * RH / 240.0f;
    cf_n = CF_N;
    for (int i = 0; i < CF_N; i++) {
        Conf *c = &cf[i];
        bool left = i & 1;
        c->x = left ? -10 : RW + 10; c->y = RH * frange(0.55f, 0.9f);
        float a = frange(0.55f, 1.25f), sp = frange(160, 330) * RH / 240.0f;
        c->vx = (left ? 1 : -1) * cosf(a) * sp; c->vy = -sinf(a) * sp;
        c->a = frange(0, 6.28f); c->va = frange(-5, 5); c->fl = frange(0, 6.28f); c->vf = frange(2, 6);
        c->s = size * frange(0.8f, 1.2f); c->life = frange(2.0f, 3.0f);
    }
}
static void conf_draw(float dt) {   // moves the pieces, drawn in the 3D view by conf_draw3d
    if (!cf_n) return;
    int alive = 0;
    float g = 260 * RH / 240.0f;
    for (int i = 0; i < CF_N; i++) {
        Conf *c = &cf[i];
        if (c->life <= 0) continue;
        c->life -= dt;
        c->vy += g * dt; c->vx *= 1 - 1.6f * dt; c->vy *= 1 - 1.2f * dt;   // falls, slowed by the air
        if (c->vy > g * 0.25f) c->vy = g * 0.25f;   // flutters down
        c->x += (c->vx + sinf(c->fl * 0.5f) * 14) * dt; c->y += c->vy * dt;
        c->a += c->va * dt; c->fl += c->vf * dt;
        if (c->life <= 0 || c->y > RH + 20) { c->life = 0; continue; }
        alive++;
    }
    if (!alive) cf_n = 0;
}
static void conf_draw3d(void) {
    if (!cf_n || !lib_nv[cf_type]) return;
    const Model *m = &lib[cf_type][cf_var];
    const float Dc = 6;   // meters in front of the camera, nearer than the item shown large
    v3 r = V3(camR[0], camR[1], camR[2]), u = V3(camR[3], camR[4], camR[5]), f = V3(camR[6], camR[7], camR[8]);
    float big = fmaxf(0.3f, fmaxf(m->rad, m->hgt * 0.55f));
    float klr = lt_r, klg = lt_g, klb = lt_b, kne = neon_f, kla = lamp_f;
    uint32_t kid = tx_id; uint8_t kcls = tx_cls; bool kskip = tx_skip;
    lt_r = lt_g = lt_b = 1.05f; neon_f = 0; lamp_f = 0;   // steady light, the same by day and night
    tx_id = 0x5EED0001u; tx_cls = TC_THING; tx_skip = false; tx_force = cf_tex; tx_force_c = cf_col;
#ifdef SDLGL
    bias_add = 2048 * 19;   // never hidden behind the world
#endif
    for (int i = 0; i < CF_N; i++) {
        const Conf *c = &cf[i];
        if (c->life <= 0) continue;
        float sc = c->s * Dc / foc / big, W[9];
        rot_ypr(c->a, c->fl, c->a * 0.6f, W);
        v3 mid = vadd(cam_p, vadd(vmul(f, Dc), vadd(vmul(r, (c->x - midx) * Dc / foc), vmul(u, -(c->y - midy) * Dc / foc))));
        v3 pos = vsub(mid, vmul(V3(W[1], W[4], W[7]), m->hgt * sc * 0.5f));
        draw_model(m->p, m->n, W, pos, sc, Dc, 0, false);
    }
#ifdef SDLGL
    bias_add = 0;
#endif
    tx_force = 0; tx_id = kid; tx_cls = kcls; tx_skip = kskip;
    lt_r = klr; lt_g = klg; lt_b = klb; neon_f = kne; lamp_f = kla;
}

// ---------- the store page
static void spot_save(void);
static int cl_sel;   // the row chosen on My Collection
static int cl_lv, cl_cat, cl_sub, cl_subs[64], cl_nsub, cl_map[NCOLL], cl_n, cl_pos, cl_sort, cl_rows_sel[2];   // Inventory Collection: 0 kinds, 1 smaller kinds, 2 the things. cl_map: their places in the collection
static double pv_now_ms(void);
static int cl_menu = -1;   // the car choices open on My Collection: 0 Drive, 1 Change Look, 2 Rename
static Site st_cur;   // the store being visited
static int st_bundle, bd_cat, bd_type, bd_arm; static bool bd_own, bd_sell;   // a whole group, checked before buying or selling all of it: st_bundle 1 showing, bd_cat and bd_type -1 for any, bd_arm asking
static Item cat_it[200];
static int ncat;
static int st_lv, st_sel[9], st_scroll, st_cat, st_sub;   // level: 0 home, 1 kinds of thing, 2 one kind, 3 the items, 4 the things to sell, 5 sets, 6 kinds you have, 7 one kind you have, 8 Give. st_cat and st_sub -1 for Everything
#define SIX (st_lv == 4 || st_lv == 5 ? 3 : st_lv)   // the row kept for each level
static int sl_cat = -1, sl_sub = -1, sl_ty[64], nsl, nsell;   // Sell: the kind and smaller kind chosen, -1 for any, and how many things are in the list
static int sub_ty[64], nsub;
static const Item *prev_it;   // the item turning in the corner
static float st_leave_x, st_leave_z;   // just left a store: not again until the car is away from it
static bool st_left;
// Traffic seen near each store. Every half second each vehicle on the road is listed under the store nearest to it,
// so a car that drives into the next town is for sale at that town's store. The list keeps the last 96.
typedef struct { uint32_t uid; uint8_t kind, var, look; float sx, sz; } SeenCar;
static SeenCar seen[96];
static int nseen;
static int st_view;   // on the item pages: 0 the list with the item on the right, 1 one item large with its worth in each town, 2 the item alone
static int st_just = -1;   // the My Collection place of a thing just bought, shown large until it is kept or taken back
static SeenCar st_sold;   // the last car bought off the road, put back on sale if it is taken back
static int st_card, st_card_sel;   // after a buy or sale: 1 just bought, 2 just sold. The choice: 0 Keep It or Done, 1 Undo
static Item st_sale;   // the thing just sold, kept until Done so Undo Sale can give it back
static int st_sale_p;
static bool st_sold_ok;
static Site tv_site[ZN_N];   // the nearest store of each kind of town, found when a store is opened
static bool tv_has[ZN_N];
static float tv_km[ZN_N];
static bool store_nearest(float x, float z, Site *out) {
    static Site ss[64];
    int n = store_near(x, z, 2600, ss, 64), bi = -1;
    float bd = 1e18f;
    for (int i = 0; i < n; i++) { float d = (ss[i].x - x) * (ss[i].x - x) + (ss[i].z - z) * (ss[i].z - z); if (d < bd) { bd = d; bi = i; } }
    if (bi < 0) return false;
    *out = ss[bi];
    return true;
}
static void seen_update(void) {
    for (int i = 0; i < MAXVEH; i++) {
        Veh *v = &veh[i];
        if (!v->on || !v->uid || v->state) continue;
        Site s;
        if (!store_nearest(v->p.x, v->p.z, &s)) continue;
        int k = 0;
        while (k < nseen && seen[k].uid != v->uid) k++;
        if (k == nseen) {
            if (nseen == 96) { memmove(seen, seen + 1, sizeof seen[0] * 95); nseen--; k = nseen; }
            nseen++;
        }
        seen[k].uid = v->uid; seen[k].kind = v->kind; seen[k].var = v->var; seen[k].look = v->look; seen[k].sx = s.x; seen[k].sz = s.z;
    }
}
static void seen_sold(uint32_t uid) {   // bought: gone from the list, and off the road
    for (int k = 0; k < nseen; k++) if (seen[k].uid == uid) { st_sold = seen[k]; st_sold_ok = true; memmove(seen + k, seen + k + 1, sizeof seen[0] * (size_t)(nseen - k - 1)); nseen--; break; }
    for (int i = 0; i < MAXVEH; i++) if (veh[i].on && veh[i].uid == uid) veh[i].on = 0;
}
static void store_catalog(void) {   // everything made around the store, each look of each kind once
    ncat = 0;
    uint32_t h = st_cur.key;
    (void)h;
    seen_update();
    for (int k = 0; k < nseen && ncat < 200; k++) {   // cars for sale: the very ones last seen driving around this store
        if (fabsf(seen[k].sx - st_cur.x) > 1 || fabsf(seen[k].sz - st_cur.z) > 1) continue;
        Item *it = &cat_it[ncat++];
        memset(it, 0, sizeof *it);
        it->type = (uint8_t)(IT_CAR + seen[k].kind); it->var = seen[k].var; it->look = seen[k].look; it->cat = CT_CARS; it->uid = seen[k].uid; it->tex = veh_tex(seen[k].uid);
        it->zone = (uint8_t)st_cur.zone; it->ox = st_cur.x; it->oz = st_cur.z;
        item_name(it);
    }
    for (int i = 0; i < CHN * CHN && ncat < 200; i++) if (chunks[i].ok && zone_at((chunks[i].cx + 0.5f) * CHUNK, (chunks[i].cz + 0.5f) * CHUNK) == st_cur.zone) for (int k = 0; k < chunks[i].n && ncat < 200; k++) {   // only land of the store's own kind of town, so a city store sells city things
        Obj *o = &chunks[i].o[k];
        if (item_cat(o->type) < 0) continue;
        float dx = o->x - st_cur.x, dz = o->z - st_cur.z;
        if (dx * dx + dz * dz > 1400 * 1400) continue;   // each thing is sold at the store nearest to its patch of land
        int gone = 0;   // 1 blown up, 2 ran off: it shows but cannot be bought until it is back
        if (!o->alive) { int r = dead_reason(o->id); gone = r == 1 ? 2 : 1; }
        bool dup = false;
        for (int j = 0; j < ncat && !dup; j++) if (cat_it[j].type == o->type && cat_it[j].var == o->var) { dup = true; if (!gone) cat_it[j].gone = 0; }   // one still standing is enough
        if (dup) continue;
        Item *it = &cat_it[ncat++];
        memset(it, 0, sizeof *it);
        it->type = o->type; it->var = o->var; it->cat = (uint8_t)item_cat(o->type); it->gone = (uint8_t)gone;
        it->zone = (uint8_t)st_cur.zone; it->ox = st_cur.x; it->oz = st_cur.z;
        item_name(it);
    }
    uint32_t rk = hash3(st_cur.key, (uint32_t)t_day, 0x5A5Eu) | 1u;   // some days one thing here is a rare find, until it is bought
    bool got = false;
    for (int i = 0; i < 16; i++) got |= rare_got[i] == rk;
    if (ncat && rk % 100 < 40 && !got) {
        Item *it = &cat_it[(rk >> 8) % (uint32_t)ncat];
        it->rare = 1;
        char nm[28]; snprintf(nm, sizeof nm, "Rare %s", it->name); snprintf(it->name, sizeof it->name, "%s", nm);
    }
}
static int tv_find(float x, float zz) {   // the nearest store of each kind of town from here, for what a thing is worth in each
    static Site ss[400];
    int n = store_near(x, zz, 9000, ss, 400), k = 0;
    for (int z = 0; z < ZN_N; z++) tv_has[z] = false;
    for (int i = 0; i < n; i++) {
        int z = ss[i].zone; float dx = ss[i].x - x, dz = ss[i].z - zz, d = sqrtf(dx * dx + dz * dz) / 1000;
        if (z < 0 || z >= ZN_N || (tv_has[z] && d >= tv_km[z])) continue;
        tv_has[z] = true; tv_km[z] = d; tv_site[z] = ss[i];
    }
    for (int z = 0; z < ZN_N; z++) k += tv_has[z];
    if (getenv("GR_INSTORE")) SDL_Log("towns: %d stores in reach, %d kinds", n, k);
    return k;
}
// a rumor a store tells on one day, about a show or sale in another town that day, true most of the time. tv_ must be found from st first
static bool rumor_at(const Site *st, int day, int *zout, TownEv *reo) {
    int cand[ZN_N], nc = 0;
    for (int z = 0; z < ZN_N; z++) if (tv_has[z] && tv_km[z] > 0.05f && town_ev(&tv_site[z], day).kind) cand[nc++] = z;
    uint32_t h = hash3(st->key, (uint32_t)day, 0x4E55u);
    int z = -1; TownEv re = {0, 0, 0};
    if (nc && h % 5) { z = cand[(h >> 4) % (uint32_t)nc]; re = town_ev(&tv_site[z], day); }   // always true
    if (z < 0 || !re.kind) return false;
    *zout = z; *reo = re;
    return true;
}
static bool want_lead(const Site *st, int day, int *zout, TownEv *reo) {   // the nearest town that wants things from this kind of town
    int best = -1;
    for (int z = 0; z < ZN_N; z++) {
        int wc, wz, wp;
        if (!tv_has[z] || tv_km[z] < 0.05f || !wanted_at(&tv_site[z], day, &wc, &wz, &wp) || wz != st->zone) continue;
        if (best < 0 || tv_km[z] < tv_km[best]) { best = z; reo->kind = EV_WANT; reo->cat = wc | wz << 2; reo->pct = wp; }
    }
    if (best < 0) return false;
    *zout = best;
    return true;
}
// ---------- Rumors Heard: every rumor a store has told, newest first, kept with the world. Only numbers are kept, the
// names are made again from the places, so nothing typed can get in
#define RM_MAX 80
typedef struct { int day; float hx, hz, ax, az; uint8_t kind, cat, pct; } Rumor;
static Rumor rm[RM_MAX];
static int rm_n, rm_sel;
static bool rm_loaded;
static uint32_t rm_seed;
static void rumor_save(void) {
    char *b = malloc(RM_MAX * 80 + 32);
    if (!b) return;
    int o = snprintf(b, 32, "seed %u\n", (unsigned)wseed);
    for (int i = 0; i < rm_n; i++) o += snprintf(b + o, 80, "%d %.0f %.0f %.0f %.0f %d %d %d\n", rm[i].day, rm[i].hx, rm[i].hz, rm[i].ax, rm[i].az, rm[i].kind, rm[i].cat, rm[i].pct);
    blob_save("rumors", b);
    free(b);
}
static void rumor_add(int day, const Site *h, const Site *a, TownEv re, bool save) {
    for (int i = 0; i < rm_n; i++) {
        if (re.kind != EV_WANT && rm[i].kind != EV_WANT && rm[i].day == day && fabsf(rm[i].hx - h->x) < 1 && fabsf(rm[i].hz - h->z) < 1) return;   // heard there that day already
        if (re.kind == EV_WANT && rm[i].kind == EV_WANT && rm[i].day / 3 == day / 3 && fabsf(rm[i].ax - a->x) < 1 && fabsf(rm[i].az - a->z) < 1) return;   // the same order, heard already
    }
    if (rm_n == RM_MAX) { memmove(rm, rm + 1, sizeof rm[0] * (RM_MAX - 1)); rm_n--; }
    Rumor *r = &rm[rm_n++];
    r->day = day; r->hx = h->x; r->hz = h->z; r->ax = a->x; r->az = a->z; r->kind = (uint8_t)re.kind; r->cat = (uint8_t)re.cat; r->pct = (uint8_t)re.pct;
    if (save) rumor_save();
}
static bool store_nearest(float x, float z, Site *out);
static int tv_find(float x, float zz);
static void rumor_load(void) {
    if (rm_loaded && rm_seed == wseed) return;   // read again for a new or loaded world
    rm_loaded = true; rm_seed = wseed; rm_n = 0;
    char *s = blob_load("rumors");
    unsigned sd = 0;
    bool mine = false;
    if (s) {
        char *line = strtok(s, "\n");
        if (line && sscanf(line, "seed %u", &sd) == 1 && sd == (unsigned)wseed) mine = true;   // kept for this world, not another
        if (mine) for (line = strtok(NULL, "\n"); line && rm_n < RM_MAX; line = strtok(NULL, "\n")) {
            Rumor r; int k, c, p;
            if (sscanf(line, "%d %f %f %f %f %d %d %d", &r.day, &r.hx, &r.hz, &r.ax, &r.az, &k, &c, &p) != 8) continue;
            if (r.day < 0 || k < EV_SHOW || k > EV_WANT || c < 0 || c >= (k == EV_WANT ? CT_N * ZN_N : CT_N) || p < 0 || p > 100 || !isfinite(r.hx) || !isfinite(r.hz) || !isfinite(r.ax) || !isfinite(r.az) || fabsf(r.hx) > 1e7f || fabsf(r.hz) > 1e7f || fabsf(r.ax) > 1e7f || fabsf(r.az) > 1e7f) continue;   // nothing odd from a file gets in
            r.kind = (uint8_t)k; r.cat = (uint8_t)c; r.pct = (uint8_t)p;
            rm[rm_n++] = r;
        }
        free(s);
    }
    if (mine) return;
    // A world from before Rumors Heard: the store of the home town, where the world began, told the same rumors then as it would now,
    // since a rumor is made from the store and the day. Its first one goes in the list.
    Site home;
    if (store_nearest(ns_x(0, 0), 0, &home) && tv_find(home.x, home.z)) {
        for (int d = 0; d <= t_day && d < 4000; d++) { int z; TownEv re; if (rumor_at(&home, d, &z, &re)) { rumor_add(d, &home, &tv_site[z], re, false); break; } }
        if (state == ST_STORE) tv_find(st_cur.x, st_cur.z);
    }
    rumor_save();
}
static void rumor_note(const Site *st) {   // going into a store: its rumor today goes in the list
    rumor_load();
    int z; TownEv re;
    if (rumor_at(st, t_day, &z, &re)) rumor_add(t_day, st, &tv_site[z], re, true);
    if (want_lead(st, t_day, &z, &re)) rumor_add(t_day, st, &tv_site[z], re, true);
}
static bool leave_ask; static int leave_row;   // asked before leaving, only when something was bought on this visit
static bool cl_look, cl_far;   // My Collection: one thing large with its worth in each town. cl_far: away from a store, priced at the nearest one
static void store_open(const Site *st) {
    st_cur = *st;
    list_hold(); mk_held = true; leave_ask = false;
    store_catalog();
    if (getenv("GR_INSTORE")) { int nc = 0; for (int j = 0; j < ncat; j++) nc += cat_it[j].cat == CT_CARS; SDL_Log("store open: %d cars of %d seen, %d things", nc, nseen, ncat); }
    st_lv = 0; memset(st_sel, 0, sizeof st_sel); st_scroll = 0; prev_it = NULL; st_view = 0; st_just = -1; st_bundle = 0; bd_arm = 0;
    for (int i = 0; i < ncoll; i++) coll[i].ret = false;   // only what is bought on this visit can go back
    rumor_load();   // first, it may look up the home town's store
    tv_find(st->x, st->z);
    rumor_note(st);
    pc.spd = 0; pc.vel = V3(0, 0, 0); pc.cruise = false;
    cl_far = false;   // everything looked at in here is priced here
    state = ST_STORE;
    spot_save();   // the last store is always a safe place to come back to
}
static void sale_final(void) {   // the sale is kept: it goes in the ledger now
    if (st_card == 2 && st_sale.paid > 0) lg_add(st_sale.name, st_sale_p - (int)st_sale.paid);
    if (st_card == 2) st_card = 0;
}
static void store_close(void) { mk_held = false; leave_ask = false; sale_final(); st_card = 0; spot_save(); st_left = true; st_leave_x = pc.p.x; st_leave_z = pc.p.z;   // measured from where the car is when it comes out
    prev_it = NULL; state = ST_PLAY; st_view = 0; st_just = -1;
    for (int i = 0; i < ncoll; i++) coll[i].ret = false; }
static const Site *store_by_door(void) {   // the nearest store when the car is on the ground within 40 m of its front, for Go Into Store in the menu
    if (!near_n || fly.on || pc.dead) return NULL;
    const Site *st = &near_st[0];
    float fx = st->x + sinf(st->yaw) * 10, fz = st->z + cosf(st->yaw) * 10, dx = pc.p.x - fx, dz = pc.p.z - fz;
    return dx * dx + dz * dz < 40 * 40 ? st : NULL;
}
static void store_check(void) {   // stopping in front of a store goes in
    if (!near_n || fly.on || pc.dead) return;
    const Site *st = &near_st[0];
    float fx = st->x + sinf(st->yaw) * 10, fz = st->z + cosf(st->yaw) * 10, dx = pc.p.x - fx, dz = pc.p.z - fz;
    if (st_left) { float lx = pc.p.x - st_leave_x, lz = pc.p.z - st_leave_z; if (lx * lx + lz * lz > 12 * 12) st_left = false; return; }   // a few car lengths away and back in front goes in again
    if (dx * dx + dz * dz < 9 * 9 && fabsf(pc.spd) < 3) store_open(st);
}
// Sorting: lists start by value, and O (Y on a game pad) switches to the other order and back.
static int tv_sort = 1;   // the town list on one thing: 1 best worth first, 0 nearest first
static int it_sort;   // the things for sale: 0 dearest first, 1 best gain elsewhere first
static int sl_sort;   // the Sell list: 0 pays most first, 1 best profit first
static int buy_at(const Item *it, const Site *st, int day);
static int avg_price(int cat, int type, int *lo, int *hi);
static int item_gain(const Item *it) {   // how much more than the price here the best nearby kind of town pays, in percent
    int p = buy_at(it, &st_cur, t_day), bv = 0;
    for (int z = 0; z < ZN_N; z++) if (tv_has[z] && tv_km[z] >= 0.05f) { int v = sell_price(it, &tv_site[z]); if (v > bv) bv = v; }
    return p > 0 ? (bv - p) * 100 / p : 0;
}
static int same_price(const Item *a, const Item *b) { return a->type != b->type ? a->type - b->type : a->var != b->var ? a->var - b->var : strcmp(a->name, b->name); }   // equal prices: like things together, by name
static int sub_items(Item **out) {   // the items of the chosen kind, in the chosen order
    int n = 0, key[200];
    for (int i = 0; i < ncat && n < 200; i++) if ((st_cat < 0 || cat_it[i].cat == st_cat) && (st_sub < 0 || cat_it[i].type == sub_ty[st_sub])) { key[n] = it_sort ? item_gain(&cat_it[i]) : buy_at(&cat_it[i], &st_cur, t_day); out[n++] = &cat_it[i]; }
    for (int i = 1; i < n; i++) { Item *o = out[i]; int k = key[i], j = i - 1; while (j >= 0 && (key[j] < k || (key[j] == k && same_price(out[j], o) > 0))) { out[j + 1] = out[j]; key[j + 1] = key[j]; j--; } out[j + 1] = o; key[j + 1] = k; }
    return n;
}
static int owned_count(const Item *it) { int n = 0; for (int i = 0; i < ncoll; i++) n += coll[i].type == it->type && coll[i].var == it->var; return n; }
static bool for_sale(const Item *it) { return !it->gone && !owned_count(it); }   // what the counts and price ranges in Buy are made of
static void sell_sort(void);
static const char *kind_nm(int t) { return t >= IT_CAR ? VK_NAME[(t - IT_CAR) % V_KINDS] : TY_NAME[t]; }
static bool pv_full;   // the store page shows an item: the whole screen is dimmed behind it in 3D, the item stays bright
// ---------- Giving: every town has causes to give to, in six tiers. Giving to three causes of a tier anywhere opens the next.
// Each town's cause is done once, and with every town having its own, there is always more to give to.
#define GV_N 36
#define GV_TIER 6
static const char *const GV_NAME[GV_N] = {
    "Park Benches", "Tree Planting", "Little Free Library", "Bike Racks", "Picnic Tables", "Bird Houses",
    "Playground", "Dog Park", "Community Garden", "Skate Park", "Food Pantry", "Bus Shelter",
    "Library Wing", "Animal Shelter", "Fire Truck", "School Gym", "Swimming Pool", "Music Room",
    "Hospital Wing", "Museum Hall", "Science Center", "Children's Ward", "Community Center", "Theater",
    "University Wing", "Research Lab", "Observatory", "Aquarium", "Botanical Garden", "Stadium",
    "New Hospital", "Space Museum", "Zoo", "University Campus", "Wildlife Reserve", "Clean Water Plant"};
static const int GV_COST[GV_N] = {
    150, 200, 250, 300, 400, 500,
    1000, 1500, 1800, 2200, 2500, 3000,
    5000, 7000, 9000, 11000, 13000, 15000,
    25000, 35000, 45000, 55000, 65000, 75000,
    100000, 150000, 200000, 300000, 400000, 500000,
    1000000, 1500000, 2000000, 3000000, 4000000, 5000000};
#define GV_MAX 512
typedef struct { uint32_t key; uint8_t cause; int32_t given; } Gift;
static Gift gv[GV_MAX];
static int gv_n;
static bool gv_loaded;
static uint32_t gv_seed;
static int gv_sel;
static void gv_load(void) {
    if (gv_loaded && gv_seed == (uint32_t)wseed) return;
    gv_loaded = true; gv_seed = (uint32_t)wseed; gv_n = 0;
    char *b = blob_load("giving");
    if (!b) return;
    unsigned sd = 0; char *line = strtok(b, "\n");
    if (line && sscanf(line, "seed %u", &sd) == 1 && sd == (unsigned)wseed)
        for (line = strtok(NULL, "\n"); line && gv_n < GV_MAX; line = strtok(NULL, "\n")) {
            unsigned k; int c, g;
            if (sscanf(line, "%u %d %d", &k, &c, &g) != 3 || c < 0 || c >= GV_N || g <= 0 || g > GV_COST[c]) continue;
            gv[gv_n++] = (Gift){k, (uint8_t)c, g};
        }
    free(b);
}
static void gv_save(void) {
    char *b = malloc(GV_MAX * 32 + 32); if (!b) return;
    int o = snprintf(b, 32, "seed %u\n", (unsigned)wseed);
    for (int i = 0; i < gv_n; i++) o += snprintf(b + o, 32, "%u %d %d\n", (unsigned)gv[i].key, gv[i].cause, (int)gv[i].given);
    blob_save("giving", b); free(b);
}
static int gv_given(uint32_t key, int c) { gv_load(); for (int i = 0; i < gv_n; i++) if (gv[i].key == key && gv[i].cause == c) return gv[i].given; return 0; }
static void gv_totals(int64_t *total, int *done, int *done_tier) {   // done_tier holds GV_TIER counts
    gv_load(); *total = 0; *done = 0;
    for (int t = 0; t < GV_TIER; t++) done_tier[t] = 0;
    for (int i = 0; i < gv_n; i++) { *total += gv[i].given; if (gv[i].given >= GV_COST[gv[i].cause]) { (*done)++; done_tier[gv[i].cause / 6]++; } }
}
static int64_t gv_total_all(void) { int64_t t; int d, dt[GV_TIER]; gv_totals(&t, &d, dt); return t; }
static int gv_open_tiers(void) { int64_t t; int d, dt[GV_TIER]; gv_totals(&t, &d, dt); int n = 1; while (n < GV_TIER && dt[n - 1] >= 3) n++; return n; }
static const char *gv_title(int64_t total) {
    static const int64_t AT[9] = {0, 1, 1000, 10000, 50000, 250000, 1000000, 5000000, 20000000};
    static const char *const NM[9] = {"Just Starting", "Helper", "Good Neighbor", "Town Friend", "Local Hero", "Big Heart", "Champion", "Legend of Giving", "Giver of the Ages"};
    int k = 0; while (k < 8 && total >= AT[k + 1]) k++;
    return NM[k];
}
static int gv_rows(int *out) { int n = 0, ot = gv_open_tiers(); for (int c = 0; c < ot * 6; c++) out[n++] = c; return n; }
static void row_give(int i, int x0, int x1, int y, bool on) {
    int rc[GV_N]; gv_rows(rc);
    int c = rc[i], g = gv_given(st_cur.key, c);
    char b[48];
    bool done = g >= GV_COST[c];
    text(F0, GV_NAME[c], x0, y, on ? GOLD : done ? DIM : WHITE);
    if (done) snprintf(b, sizeof b, "Done");
    else if (g) snprintf(b, sizeof b, "$%d of $%d", g, GV_COST[c]);
    else snprintf(b, sizeof b, "$%d", GV_COST[c]);
    text(F0, b, x1 - text_w(F0, b), y, done ? GOLD : g ? rgb565(150, 230, 150) : DIM);
}
static void gv_give(int row) {   // gives as much as you have toward it, up to what it still needs
    int rc[GV_N], n = gv_rows(rc);
    if (row < 0 || row >= n) return;
    int c = rc[row], g = gv_given(st_cur.key, c), need = GV_COST[c] - g;
    char b[64];
    if (need <= 0) { pop("Already Done, Thank You"); return; }
    if (coins <= 0) { pop("No Money to Give"); return; }
    int amt = coins < need ? coins : need, ot = gv_open_tiers();
    coins -= amt; settings_set("gr_coins", coins);
    Gift *f = NULL;
    for (int i = 0; i < gv_n; i++) if (gv[i].key == st_cur.key && gv[i].cause == c) f = &gv[i];
    if (!f && gv_n < GV_MAX) { f = &gv[gv_n++]; *f = (Gift){st_cur.key, (uint8_t)c, 0}; }
    if (f) f->given += amt;
    gv_save();
    if (amt == need) {
        snprintf(b, sizeof b, "%s %s Done!", town_name(st_cur.x, st_cur.z), GV_NAME[c]); pop(b); msg2_t = 3;
        if (gv_open_tiers() > ot) { pop("Bigger Causes Open Now"); msg2_t = 3; }
        confetti();
    } else { snprintf(b, sizeof b, "Gave $%d, $%d to Go", amt, need - amt); pop(b); }
}
// The store's front page rows. Fill Up shows while Costs are on.
enum { FR_BUY, FR_SELL, FR_INV, FR_SETS, FR_RUMOR, FR_GIVE, FR_GAS, FR_FIX, FR_LEAVE };
static int front_rows(int *out) {
    int n = 0;
    for (int r = FR_BUY; r <= FR_LEAVE; r++) { if ((r == FR_GAS || r == FR_FIX) && !costs_on()) continue; out[n++] = r; }
    return n;
}
// Fixing the car at a store: $2 to $7 for each point of damage by Economy, a little up or down by store.
static int fix_cost(const Site *st) { float v = (100 - pc.hp) * eco()->fix * (0.9f + (hash3(st->key, wseed, 0xF1Bu) % 21) / 100.0f); return pc.hp >= 99.5f ? 0 : (int)ceilf(v); }
static void car_fix(void) {
    char b[48];
    int cost = fix_cost(&st_cur);
    if (cost <= 0) { pop("Car Is in Good Shape"); return; }
    if (coins <= 0) { pop("No Money for Repairs"); return; }
    if (coins < cost) { pc.hp = fminf(100, pc.hp + (100 - pc.hp) * coins / cost); snprintf(b, sizeof b, "Fixed %s of Damage", cash_s(coins)); coins = 0; }
    else { coins -= cost; pc.hp = 100; snprintf(b, sizeof b, "Car Fixed for %s", cash_s(cost)); }
    hp_keep(); settings_set("gr_coins", coins); pop(b);
}
// A full tank's price at a store: by Economy and the size of the tank, more the farther the store is from where the roads begin, a little up or down by store.
static int gas_price(const Site *st) {
    float km = sqrtf(st->x * st->x + st->z * st->z) / 1000;
    float v = eco()->gas * (1 + fminf(0.6f, km / 50)) * (0.88f + (hash3(st->key, wseed, 0x6A5u) % 25) / 100.0f);
    return (int)(v * TANK_X[tank_ix()]);
}
static int gas_cost(const Site *st) { return (int)ceilf(gas_price(st) * (1 - fuel_lvl())); }
static void gas_fill(void) {
    char b[48];
    int full = gas_price(&st_cur), cost = gas_cost(&st_cur);
    if (fuel_lvl() >= 0.995f) { pop("Tank Is Full"); return; }
    if (coins <= 0) { pop("No Money for Gas"); return; }
    if (coins < cost) { fuel_put(fuel + (float)coins / full); snprintf(b, sizeof b, "Bought $%d of Gas", coins); coins = 0; }
    else { coins -= cost; fuel_put(1); snprintf(b, sizeof b, "Filled Up for $%d", cost); }
    settings_set("gr_coins", coins); pop(b);
}
// Roadside assistance puts the car back on the road. Out of gas with Costs on, it brings one standard tank at double a nearby store's price, paid even when broke.
static void roadside(void) {
    place_on_road(pc.p.x, pc.p.z, pc.yaw);
    if (!costs_on() || fuel_lvl() > 0.001f) { cover("Roadside Assistance Arrived"); return; }
    int cost = 2 * (near_n > 0 ? gas_price(&near_st[0]) / TANK_X[tank_ix()] : eco()->gas);
    coins -= cost; settings_set("gr_coins", coins); fuel_put(1.0f / TANK_X[tank_ix()]);
    char b[48]; snprintf(b, sizeof b, "Roadside Gas Delivered, %s", cash_s(cost)); cover(b);
}
static int st_rows(void) {
    if (st_lv == 0) { int fr[FR_LEAVE + 1]; return front_rows(fr); }
    if (st_lv == 8) { int rc[GV_N]; return gv_rows(rc); }
    if (st_lv == 5) return 0;
    if (st_lv == 1 || st_lv == 6) return CT_N + 1;   // Everything, then each kind
    if (st_lv == 2) return nsub;
    if (st_lv == 7) return nsl;
    if (st_lv == 3) { Item *tmp[200]; return sub_items(tmp); }
    sell_sort(); return nsell;
}
static void list_move(int d, int n) {
    if (n <= 0) return;
    int *s = &st_sel[SIX];
    *s = (*s + d + n) % n;
}
static uint16_t wasd(uint16_t c) { return c == K_W ? K_UP : c == K_S ? K_DOWN : c == K_A ? K_LEFT : c == K_D ? K_RIGHT : c; }   // W A S D work like the arrows in the store
static void coll_remove(int i) {   // gone from My Collection, the car being driven too
    bool drove = drive_it == i;
    coll[i] = coll[--ncoll]; coll_save();
    if (drove) drive_it = -1; else if (drive_it == ncoll) drive_it = i;   // the last one moved into the gone one's place
    settings_set("gr_drive", drive_it + 1);
    if (drove) build_player();
    st_just = -1;
}
// Buy or Sell on a kind row, like Cats, or a whole kind like Animals, or Everything: the group priced together on one page,
// which asks once. Buy or Enter again buys every one you do not have yet, or sells every one you have.
static bool bd_in(const Item *it) { return (bd_cat < 0 || it->cat == bd_cat) && (bd_type < 0 || it->type == bd_type); }
static int sell_now(const Item *it) { return it->ret ? (int)it->paid : sell_at(it, &st_cur, t_day); }   // bought on this visit: it goes back for what was paid
// A group goes at the sum of the prices shown, the same as one by one.
static int group_sell(const Item *it) { return it->ret ? (int)it->paid : sell_now(it); }
static int group_buy(const Item *it) { return buy_at(it, &st_cur, t_day); }
static int bundle_items(Item **out) {   // out holds NCOLL. To buy: the ones not had yet. To sell, or bd_own: your own of that group
    int n = 0;
    if (bd_own || bd_sell) { for (int i = 0; i < ncoll; i++) if (bd_in(&coll[i])) out[n++] = &coll[i]; return n; }
    for (int i = 0; i < ncat && n < 200; i++) { Item *it = &cat_it[i]; if (!bd_in(it) || owned_count(it) || it->gone) continue; bool dup = false; for (int j = 0; j < n; j++) dup |= out[j]->type == it->type && out[j]->var == it->var; if (!dup) out[n++] = it; }
    return n;
}
static void bundle_buy(void) {
    Item *bi[NCOLL], copy[200]; int pr[200];
    int n = bundle_items(bi), tot = 0;
    for (int i = 0; i < n; i++) { copy[i] = *bi[i]; pr[i] = group_buy(bi[i]); tot += pr[i]; }   // copies, since the catalog is made again after
    char b[48];
    if (!n) { pop("You Have All of These"); return; }
    if (ncoll + n > NCOLL) { pop("Collection Is Full"); return; }
    if (coins < tot) { snprintf(b, sizeof b, "Needs $%d More", tot - coins); pop(b); return; }
    for (int i = 0; i < n; i++) {
        Item got = copy[i];
        int p = pr[i];
        coins -= p;
        if (got.uid) seen_sold(got.uid);
        got.uid = 0; got.paid = p; got.ret = true;   // each can still go back from Sell on this visit
        if (got.rare) { static int rg2; rare_got[rg2++ % 16] = hash3(st_cur.key, (uint32_t)t_day, 0x5A5Eu) | 1u; }
        coll[ncoll++] = got;
    }
    for (int i = 0; i < n; i++) mk_add(&st_cur, copy[i].type, 0, 1);   // after, so every price in the bundle stays what was shown
    settings_set("gr_coins", coins); st_sold_ok = false;
    coll_save(); store_catalog(); sets_check();
    snprintf(b, sizeof b, "Bought %d for $%d", n, tot); pop(b); msg2_t = 2.5f;
    st_bundle = 0; confetti();
}
static void bundle_sell(void) {   // every one of the group you have. Things bought on this visit go back for what was paid
    sale_final();
    int n = 0, tot = 0, w = 0, nd = -1, mt[NCOLL]; bool mr[NCOLL];
    bool drove = false;
    for (int i = 0; i < ncoll; i++) {
        Item *it = &coll[i];
        if (!bd_in(it)) { if (i == drive_it) nd = w; coll[w++] = *it; continue; }
        int p = group_sell(it);
        if (it->ret && it->rare) { uint32_t rk = hash3(st_cur.key, (uint32_t)t_day, 0x5A5Eu) | 1u; for (int k = 0; k < 16; k++) if (rare_got[k] == rk) rare_got[k] = 0; }
        if (!it->ret && it->paid > 0) lg_add(it->name, p - (int)it->paid);
        if (i == drive_it) drove = true;
        mt[n] = it->type; mr[n] = it->ret;
        coins += p; tot += p; n++;
    }
    if (!n) { pop("Nothing to Sell"); return; }
    for (int i = 0; i < n; i++) mk_add(&st_cur, mt[i], mr[i] ? 0 : 1, mr[i] ? -1 : 0);
    ncoll = w; drive_it = drove ? -1 : drive_it == -2 ? -2 : nd;
    coll_save(); settings_set("gr_drive", drive_it + 1); settings_set("gr_coins", coins);
    if (drove) build_player();
    st_just = -1; st_bundle = 0;
    store_catalog();
    char b[48]; snprintf(b, sizeof b, "Sold %d for $%d", n, tot); pop(b); msg2_t = 2.5f;
    confetti();
}
static void group_open(bool sell, int cat, int type) {   // Buy or Sell on a group row: its page, already asking
    Item *bi[NCOLL];
    bd_own = false; bd_sell = sell; bd_cat = cat; bd_type = type;
    if (!bundle_items(bi)) { pop(sell ? "Nothing to Sell" : "You Have All of These"); return; }
    st_bundle = 1; bd_arm = 1;
}
static void store_buy(const Item *it);
static void store_sell(int i);
static void card_close(bool undo);
static void buy_now(const Item *it) { store_buy(it); if (st_card == 1) { st_card = 0; st_just = -1; } st_view = 0; }   // Buy on a row: no card, Sell lists it as Undo Buy
static void sell_now_row(int ix) { store_sell(ix); if (st_card == 2) card_close(false); st_view = 0; }
static void store_buy(const Item *it) {
    int p = buy_at(it, &st_cur, t_day);
    char b[48];
    if (owned_count(it)) { pop("You Already Have One"); return; }   // one of each thing
    if (it->gone) { pop(it->gone == 2 ? "It Ran Off, Back Later" : "It Was Blown Up, Back Later"); return; }
    if (ncoll >= NCOLL) { pop("Collection Is Full"); return; }
    if (coins < p) { snprintf(b, sizeof b, "Needs $%d More", p - coins); pop(b); return; }
    coins -= p; settings_set("gr_coins", coins);
    st_sold_ok = false;
    Item got = *it;
    if (got.uid) seen_sold(got.uid);
    got.uid = 0; got.paid = p; got.ret = true;
    coll[ncoll] = got;
    st_just = ncoll++;
    mk_add(&st_cur, got.type, 0, 1);
    if (got.rare) { static int rg; rare_got[rg++ % 16] = hash3(st_cur.key, (uint32_t)t_day, 0x5A5Eu) | 1u; }
    coll_save(); store_catalog(); sets_check();
    snprintf(b, sizeof b, "Bought for $%d", p); pop(b);
    st_card = 1; st_card_sel = 0; confetti();
}
static void store_sell(int i) {   // a thing bought on this visit goes back for what was paid
    Item *it = &coll[i];
    char b[48];
    bool back = it->ret;
    int p = back ? it->paid : sell_at(it, &st_cur, t_day);
    if (back && it->rare) { uint32_t rk = hash3(st_cur.key, (uint32_t)t_day, 0x5A5Eu) | 1u; for (int k = 0; k < 16; k++) if (rare_got[k] == rk) rare_got[k] = 0; }   // taken back: the rare find is for sale again
    if (!back) { sale_final(); st_sale = *it; st_sale.ret = false; st_sale_p = p; }
    if (back && it->type >= IT_CAR && st_sold_ok && it->tex == veh_tex(st_sold.uid) && nseen < 96) { seen[nseen++] = st_sold; st_sold_ok = false; }   // the car goes back on sale
    coins += p; settings_set("gr_coins", coins);
    mk_add(&st_cur, it->type, back ? 0 : 1, back ? -1 : 0);
    snprintf(b, sizeof b, back ? "Undid Buy, $%d Back" : "Sold for $%d", p); pop(b);
    coll_remove(i);
    store_catalog();
    if (!back) { st_card = 2; st_card_sel = 0; }
    confetti();
}
static void sale_undo(void) {   // the thing comes back and the money goes back to the store
    if (st_card != 2) return;
    st_card = 0;
    if (ncoll >= NCOLL) return;
    coins -= st_sale_p; if (coins < 0) coins = 0;
    settings_set("gr_coins", coins);
    coll[ncoll++] = st_sale; coll_save();
    mk_add(&st_cur, st_sale.type, -1, 0);
    pop("Undid Sale"); confetti();
}
static void card_close(bool undo) {   // Keep It or Done goes back to the list. Undo takes back the buy or the sale
    if (st_card == 1) { int j = st_just; st_just = -1; st_card = 0; if (undo && j >= 0 && j < ncoll && coll[j].ret) store_sell(j); }
    else if (st_card == 2) { if (undo) sale_undo(); else sale_final(); }
    st_card = 0; st_just = -1; st_view = 0;
}
static void sell_sort(void);
static int sell_ix(int r);
static void bundle_key(uint16_t c) {
    if (bd_own) { if (c == K_O) tv_sort ^= 1; else if (c == K_ESC || c == K_M || c == K_V || c == K_ENTER) st_bundle = 0; return; }
    bool yes = c == K_ENTER || c == K_SPACE || c == K_V || c == K_B;
    if (yes && bd_arm) { bd_arm = 0; if (bd_sell) bundle_sell(); else { int had = ncoll; bundle_buy(); if (ncoll > had && (st_lv == 1 || st_lv == 2) && st_sel[SIX] < st_rows() - 1) st_sel[SIX]++; } return; }
    if (yes) { Item *bi[NCOLL]; if (bundle_items(bi)) bd_arm = 1; else pop(bd_sell ? "Nothing to Sell" : "You Have All of These"); return; }
    if (c == K_O) tv_sort ^= 1;
    else if (c == K_ESC || c == K_M) st_bundle = 0;
}
static bool pv_look(void) { return (state == ST_STORE && (st_lv == 3 || st_lv == 4) && (st_view || st_just >= 0 || st_card)) || (state == ST_COLL && cl_look); }   // one item large: W S tilt it, A D zoom
static bool store_bought(void) { if (!mk_held) return false; for (int i = 0; i < ncoll; i++) if (coll[i].ret) return true; return false; }   // in a store, with something bought on this visit and not undone
static void store_leave(void) { if (store_bought()) { leave_ask = true; leave_row = 0; } else store_close(); }
static void leave_key(uint16_t c) {   // Keep Shopping is picked first, Back stays too
    if (c == K_UP || c == K_DOWN || c == K_W || c == K_S) leave_row ^= 1;
    else if (c == K_ESC || c == K_M) leave_ask = gp_on = false;
    else if (c == K_ENTER || c == K_SPACE) { leave_ask = false; if (!leave_row) gp_on = false; else if (gp_on) go_pick_do(); else store_close(); }
}
static void leave_draw(void) {
    static const char *const T = "Are You Sure You Want to Leave?", *const L = "We may not have these deals next time!", *const G[2] = {"Keep Shopping", "Leave"};
    int w = text_w(F0, L) + 12, x0 = RW / 2 - w / 2, y0 = RH / 2 - 14, a0 = x0 - 8, a1 = x0 + w + 8, b0 = y0 - 38, b1 = y0 + 34;
    fill_rect(a0, b0, a1, b1, rgb565(12, 12, 18));
    gold_frame(a0, b0, a1, b1);
    text_c(F0, T, RW / 2, b0 + 7, GOLD); text_c(F0, L, RW / 2, b0 + 21, WHITE);
    for (int k = 0; k < 2; k++) { int y = y0 + k * 14; if (k == leave_row) gloss_rect(x0, y - 1, x0 + w, y + 12, sel_bar()); text_c(F0, G[k], RW / 2, y, k == leave_row ? GOLD : WHITE); }
}
static void store_key(uint16_t c) {
    if (leave_ask) { leave_key(c); return; }
    if (st_bundle) { bundle_key(c); return; }
    bool items = st_lv == 3 || st_lv == 4;
    if (!pv_look()) c = wasd(c);   // in the list W A S D work like the arrows
    int n = st_rows(), *s = &st_sel[SIX];
    if (*s >= n) *s = n ? n - 1 : 0;
    if (pv_look()) {
        if (c == K_V) { st_view = st_view == 2 ? 1 : 2; return; }
        if (c == K_O) { tv_sort ^= 1; return; }
        if (st_card) {   // just bought or sold: two choices, Keep It or Done first. Back keeps it too, only Undo changes the money
            if (c == K_UP || c == K_DOWN) st_card_sel ^= 1;
            else if (c == K_ENTER || c == K_SPACE) card_close(st_card_sel == 1);
            else if (c == K_ESC || c == K_M) card_close(false);
            return;
        }
        if (c == K_UP) list_move(-1, n);
        else if (c == K_DOWN) list_move(1, n);
        else if (c == K_ESC || c == K_M) st_view = st_view == 2 ? 1 : 0;
        else if ((c == K_ENTER || c == K_SPACE) && *s < n) {
            if (st_lv == 3) { Item *it[200]; sub_items(it); store_buy(it[*s]); }
            else { sell_sort(); int ix = sell_ix(*s); bool undo = coll[ix].ret; store_sell(ix); sell_sort(); if (*s >= nsell && nsell) *s = nsell - 1; if (undo) st_view = 0; }
        }
        if (!st_rows() && !st_card) st_view = 0;
        return;
    }
    if ((c == K_V || c == K_B) && n > 0 && st_lv != 0 && st_lv != 5 && st_lv != 8) {   // Buy or Sell: the thing on the row at once, or all of a group after one check
        if (st_lv == 1) group_open(false, *s - 1, -1);
        else if (st_lv == 2) group_open(false, st_cat, sub_ty[*s]);
        else if (st_lv == 6) group_open(true, *s - 1, -1);
        else if (st_lv == 7) group_open(true, sl_cat, sl_ty[*s]);
        else if (st_lv == 3) {   // then on to the next one down that can still be bought, so the same button buys again. At the end of the list it stays
            Item *it[200], next; bool more = false; int had = ncoll; sub_items(it); bool pass = !for_sale(it[*s]);   // one you have, or that is gone, is passed over too
            for (int i = *s + 1; i < n && !more; i++) if (for_sale(it[i])) { next = *it[i]; more = true; }
            buy_now(it[*s]);
            if ((ncoll > had || pass) && more) { int m = sub_items(it); for (int i = 0; i < m; i++) if (it[i]->type == next.type && it[i]->var == next.var && it[i]->uid == next.uid) { *s = i; break; } }   // prices move after a buy, so it is found again by what it is
        }
        else { sell_sort(); sell_now_row(sell_ix(*s)); sell_sort(); if (*s >= nsell && nsell) *s = nsell - 1; }
        return;
    }
    if (c == K_O && st_lv == 3) { it_sort ^= 1; st_sel[3] = 0; return; }
    if (c == K_O && st_lv == 4) { sl_sort ^= 1; st_sel[3] = 0; return; }
    if (c == K_UP) list_move(-1, n);
    else if (c == K_DOWN) list_move(1, n);
    bool showing = items && n > 0;   // an item is shown on these pages: Left and Right turn it instead
    if (c == K_UP || c == K_DOWN) {}
    else if (c == K_ESC || c == K_M || (c == K_LEFT && !showing)) {
        if (st_lv == 0) store_leave();
        else if (st_lv == 5 || st_lv == 6 || st_lv == 8) st_lv = 0;
        else if (st_lv == 3) st_lv = st_cat < 0 ? 1 : 2;
        else if (st_lv == 4) st_lv = sl_cat < 0 ? 6 : 7;
        else st_lv--;
    } else if (c == K_ENTER || (c == K_RIGHT && !showing) || c == K_SPACE) {
        if (st_lv == 0) {
            int fr[FR_LEAVE + 1], fn = front_rows(fr), r = *s < fn ? fr[*s] : FR_LEAVE;
            if (r == FR_BUY) { st_lv = 1; st_sel[1] = 1; }
            else if (r == FR_SELL) { st_lv = 6; st_sel[6] = 1; }
            else if (r == FR_INV) { page_back = ST_STORE; cl_far = false; cl_sel = 0; cl_lv = 0; cl_look = false; state = ST_COLL; }
            else if (r == FR_SETS) st_lv = 5;
            else if (r == FR_RUMOR) { page_back = ST_STORE; rm_sel = 0; state = ST_RUMOR; }
            else if (r == FR_GAS) gas_fill();
            else if (r == FR_FIX) car_fix();
            else if (r == FR_GIVE) { st_lv = 8; st_sel[8] = 0; }
            else store_leave();
        } else if (st_lv == 8) gv_give(*s);
        else if (st_lv == 1 && *s == 0) { st_cat = -1; st_sub = -1; st_lv = 3; st_sel[3] = 0; }   // Everything here in one list
        else if (st_lv == 6) {
            if (*s == 0) { sl_cat = -1; sl_sub = -1; st_lv = 4; st_sel[3] = 0; }
            else { sl_cat = *s - 1; nsl = 0; for (int i = 0; i < ncoll && nsl < 64; i++) if (coll[i].cat == sl_cat) { bool have = false; for (int j = 0; j < nsl; j++) have |= sl_ty[j] == coll[i].type; if (!have) sl_ty[nsl++] = coll[i].type; } if (nsl) { st_lv = 7; st_sel[7] = 0; } }
        } else if (st_lv == 7) { if (nsl) { sl_sub = *s; st_lv = 4; st_sel[3] = 0; } }
        else if (st_lv == 1) {
            st_cat = *s - 1; nsub = 0;
            for (int i = 0; i < ncat && nsub < 64; i++) if (cat_it[i].cat == st_cat) { bool have = false; for (int j = 0; j < nsub; j++) have |= sub_ty[j] == cat_it[i].type; if (!have) sub_ty[nsub++] = cat_it[i].type; }
            { int lo, hi, k[64]; for (int i = 0; i < nsub; i++) k[i] = avg_price(st_cat, sub_ty[i], &lo, &hi);   // dearest kind first
              for (int i = 1; i < nsub; i++) { int t = sub_ty[i], kv = k[i], j = i - 1; while (j >= 0 && k[j] < kv) { sub_ty[j + 1] = sub_ty[j]; k[j + 1] = k[j]; j--; } sub_ty[j + 1] = t; k[j + 1] = kv; } }
            if (nsub) { st_lv = 2; st_sel[2] = 0; }
        } else if (st_lv == 2) { if (nsub) { st_sub = *s; st_lv = 3; st_sel[3] = 0; } }
        else if (items && n > 0) st_view = 1;   // the item large first, Enter again buys or sells
    }
}
static void tri_mark(int cx, int y, bool up, uint16_t c) { for (int k = 0; k < 4; k++) { int ry = up ? y + k : y + 3 - k; fill_rect(cx - k, ry, cx + k + 1, ry + 1, c); } }   // a small triangle: more of the list that way, or a price up or down since yesterday
static void list_rows(int n, int sel, int x0, int x1, int y0, int vis, void (*row)(int i, int x0, int x1, int y, bool on)) {   // a scrolling list
    int top = sel - vis / 2;
    if (top > n - vis) top = n - vis;
    if (top < 0) top = 0;
    for (int r = 0; r < vis && top + r < n; r++) {
        int i = top + r, y = y0 + r * 12;
        if (i == sel) gloss_rect(x0 - 3, y, x1 + 3, y + 12, sel_bar());
        row(i, x0, x1, y, i == sel);
    }
    if (top > 0) tri_mark((x0 + x1) / 2, y0 - 7, true, WHITE);
    if (top + vis < n) tri_mark((x0 + x1) / 2, y0 + vis * 12 + 3, false, WHITE);
}
static Item *rows_it[200];
// Price Range on the kind rows: the cheapest and priciest thing of that kind here, and a tiny bar. The bar is this store's price
// against the average everywhere: a mark in the middle is the average, filled left in green when cheaper here, right in red when pricier.
static bool avg_own;   // the rows are your own things, priced at what the store pays, not the things for sale
static double avg_ref;   // the same things at the average price everywhere, set by avg_price
static int avg_price(int cat, int type, int *lo, int *hi) {
    double sum = 0; int n = 0; *lo = 0; *hi = 0; avg_ref = 0;
    for (int j = 0; j < (avg_own ? ncoll : ncat); j++) {
        const Item *it = avg_own ? &coll[j] : &cat_it[j];
        if (it->cat != cat || (type >= 0 && it->type != type) || (!avg_own && !for_sale(it))) continue;
        int p = avg_own ? sell_at(it, &st_cur, t_day) : buy_at(it, &st_cur, t_day);
        if (avg_own) { double r = 0; int k = 0; for (int z = 0; z < ZN_N; z++) if (tv_has[z]) { r += sell_price(it, &tv_site[z]); k++; } avg_ref += k ? r / k : item_value(it) * 0.6; }   // what the towns around pay, on average
        else avg_ref += item_value(it);   // the asking price with no town's trend, sale or trade
        if (!n || p < *lo) *lo = p;
        if (p > *hi) *hi = p;
        sum += p; n++;
    }
    return n ? (int)(sum / n) : 0;
}
static void money_short(char *b, size_t n, int v) { if (v < 1000) snprintf(b, n, "$%d", v); else if (v < 10000) snprintf(b, n, "$%.1fk", v / 1000.0f); else snprintf(b, n, "$%dk", (v + 500) / 1000); }
static int avg_top;   // the dearest thing among the rows showing, for the bar lengths
static bool avg_wide;   // the Collection kinds page: the last column is Looks, as in 12 of 32
static int avg_px(int x1) { return x1 - text_w(F0, avg_wide ? "00 of 000" : "Count") - 6; }   // right edge of the price column
#define AVG_BW 40
static int avg_bx(int x1) { return avg_px(x1) - text_w(F0, "$0.0k-$0.0k") - 4 - AVG_BW; }
static void avg_head(int x1, int y) {
    text(F0, "Price Range", avg_px(x1) - text_w(F0, "Price Range"), y, DIM);
    text(F0, avg_wide ? "Looks" : "Count", x1 - text_w(F0, avg_wide ? "Looks" : "Count"), y, DIM);
}
static void avg_bar(int cat, int type, int x1, int y) {
    int lo, hi, p = avg_price(cat, type, &lo, &hi), px = avg_px(x1), bx = avg_bx(x1);
    int n = 0; for (int j = 0; j < (avg_own ? ncoll : ncat); j++) { const Item *it = avg_own ? &coll[j] : &cat_it[j]; n += it->cat == cat && (type < 0 || it->type == type) && (avg_own || for_sale(it)); }
    fill_rect(bx, y + 2, bx + AVG_BW, y + 6, rgb565(90, 90, 105));
    if (n && avg_ref > 0) {
        float d = (float)(p * (double)n / avg_ref) - 1;   // above 0: this store's price is over the average everywhere
        int c = bx + AVG_BW / 2, w = (int)(fminf(1, fabsf(d) / 0.3f) * (AVG_BW / 2 - 1) + 0.5f);   // 30% off or over fills one half
        bool good = avg_own ? d > 0 : d < 0;   // cheap is good when buying, paying more is good when selling
        uint16_t col = good ? rgb565(110, 210, 110) : rgb565(220, 90, 80);
        if (w > 0) { if (d < 0) fill_rect(c - w, y + 2, c, y + 6, col); else fill_rect(c, y + 2, c + w, y + 6, col); }
        fill_rect(c, y, c + 1, y + 8, WHITE);   // the average everywhere
    }
    char l[12], h[12], b[28];
    money_short(l, sizeof l, lo); money_short(h, sizeof h, hi);
    if (lo == hi) snprintf(b, sizeof b, "%s", l); else snprintf(b, sizeof b, "%s-%s", l, h);
    text(F0, b, px - text_w(F0, b), y, avg_own ? WHITE : coins >= lo ? rgb565(150, 230, 150) : rgb565(220, 110, 100));
}
static void avg_key(int x0, int y) {   // a sample bar: Cheaper, the average everywhere in the middle, Pricier
    int bx = x0 + text_w(F0, "Cheaper") + 4, c = bx + AVG_BW / 2;
    text(F0, "Cheaper", x0, y, DIM);
    fill_rect(bx, y + 2, bx + AVG_BW, y + 6, rgb565(90, 90, 105));
    fill_rect(c - AVG_BW / 4, y + 2, c, y + 6, avg_own ? rgb565(220, 90, 80) : rgb565(110, 210, 110));
    fill_rect(c, y, c + 1, y + 8, WHITE);
    text(F0, "Pricier Than Elsewhere", bx + AVG_BW + 4, y, DIM);
}
static void avg_tops(bool subs) {
    avg_top = 0;
    int n = subs ? (avg_own ? cl_nsub : nsub) : CT_N, lo, hi;
    for (int i = 0; i < n; i++) { if (subs) avg_price(avg_own ? cl_cat : st_cat, avg_own ? cl_subs[i] : sub_ty[i], &lo, &hi); else avg_price(i, -1, &lo, &hi); if (hi > avg_top) avg_top = hi; }
}
static void row_cat(int i, int x0, int x1, int y, bool on) { int k = 0; for (int j = 0; j < ncat; j++) k += cat_it[j].cat == i && for_sale(&cat_it[j]); char b[40]; snprintf(b, sizeof b, "%s", CT_NAME[i]); int fit = (avg_bx(x1) - 4 - x0) / F0->w; if (fit > 0 && fit < (int)sizeof b && (int)strlen(b) > fit) b[fit] = 0; text(F0, b, x0, y, on ? GOLD : k ? WHITE : DIM); if (k) avg_bar(i, -1, x1, y); snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM); }
static void row_cat_e(int r, int x0, int x1, int y, bool on) {   // Everything first, then each kind
    if (r) { row_cat(r - 1, x0, x1, y, on); return; }
    int k = 0; for (int j = 0; j < ncat; j++) k += for_sale(&cat_it[j]);
    char b[16]; text(F0, "Everything", x0, y, on ? GOLD : k ? WHITE : DIM); snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM);
}
static uint16_t gain_col(int price, int cost);
// Sell columns, right to left: Profit (groups only), Here, what this store pays, and Paid, what you paid
#define SC_W (text_w(F0, "-$00.0k") + 6)
#define SC_PW (text_w(F0, "-000%") + 6)
static void sell_head(int x1, bool groups, int y) {
    if (groups) x1 -= SC_PW;   // the profit percent sits right of the profit
    int xh = groups ? x1 - SC_W : x1, xd = xh - SC_W;
    if (groups) { text(F0, "Profit", x1 - text_w(F0, "Profit"), y, DIM); text(F0, "Have", xd - SC_W + 6 - text_w(F0, "Have"), y, DIM); }
    text(F0, "Here", xh - text_w(F0, "Here"), y, DIM); text(F0, "Paid", xd - text_w(F0, "Paid"), y, DIM);
}
static void row_have(const char *nm, int cat, int type, int x0, int x1, int y, bool on) {   // Sell: a group you have, how many, what you paid, what they all fetch here and the profit
    int k = 0, p = 0, pd = 0;
    for (int i = 0; i < ncoll; i++) if ((cat < 0 || coll[i].cat == cat) && (type < 0 || coll[i].type == type)) { k++; p += group_sell(&coll[i]); pd += coll[i].paid; }
    char b[40], pb[16];
    int xp = x1; x1 -= SC_PW;
    int xh = x1 - SC_W, xd = xh - SC_W, xc = xd - SC_W + 6;
    snprintf(b, sizeof b, "%s", nm);
    int fit = (xc - text_w(F0, "000") - 6 - x0) / F0->w; if (fit > 0 && fit < (int)sizeof b && (int)strlen(b) > fit) b[fit] = 0;
    text(F0, b, x0, y, on ? GOLD : k ? WHITE : DIM);
    snprintf(pb, sizeof pb, "%d", k); text(F0, pb, xc - text_w(F0, pb), y, DIM);
    if (!k) return;
    money_short(pb, sizeof pb, pd); text(F0, pb, xd - text_w(F0, pb), y, WHITE);
    money_short(pb, sizeof pb, p); text(F0, pb, xh - text_w(F0, pb), y, gain_col(p, pd));
    int g = p - pd; char m[12]; money_short(m, sizeof m, g < 0 ? -g : g); snprintf(pb, sizeof pb, "%s%s", g < 0 ? "-" : g > 0 ? "+" : "", m);
    text(F0, pb, x1 - text_w(F0, pb), y, gain_col(p, pd));
    if (pd > 0) { int pc = (int)lroundf((p - pd) * 100.0f / pd); if (pc > 999) pc = 999; if (pc < -99) pc = -99; snprintf(pb, sizeof pb, "%s%d%%", pc > 0 ? "+" : "", pc); text(F0, pb, xp - text_w(F0, pb), y, gain_col(p, pd)); }
}
static void row_scat(int r, int x0, int x1, int y, bool on) { row_have(r ? CT_NAME[r - 1] : "Everything", r - 1, -1, x0, x1, y, on); }
static void row_ssub(int r, int x0, int x1, int y, bool on) { row_have(kind_nm(sl_ty[r]), sl_cat, sl_ty[r], x0, x1, y, on); }
static void row_sub(int i, int x0, int x1, int y, bool on) {
    int t = sub_ty[i], k = 0;
    for (int j = 0; j < ncat; j++) k += cat_it[j].type == t && for_sale(&cat_it[j]);
    char b[40];
    snprintf(b, sizeof b, "%s", t >= IT_CAR ? VK_NAME[(t - IT_CAR) % V_KINDS] : TY_NAME[t]);
    int fit = (avg_bx(x1) - 4 - x0) / F0->w;   // a long name is cut short before the bar
    if (fit > 0 && fit < (int)sizeof b && (int)strlen(b) > fit) b[fit] = 0;
    text(F0, b, x0, y, on ? GOLD : k ? WHITE : DIM);
    if (k) avg_bar(st_cat, t, x1, y);
    snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM);
}
static void row_item(int i, int x0, int x1, int y, bool on) {
    Item *it = rows_it[i];
    char b[24];
    if (it->rare) gold_frame(x0 - 3, y - 2, x1 + 3, y + 11);
    char nm[28]; snprintf(nm, sizeof nm, "%s", it->name);
    if (st_sub >= 0) { const char *kn = kind_nm(it->type); size_t ln = strlen(nm), lk = strlen(kn); if (ln > lk + 1 && !strcmp(nm + ln - lk, kn) && nm[ln - lk - 1] == ' ') { nm[ln - lk - 1] = 0; ln = strlen(nm); if (ln > 4 && !strcmp(nm + ln - 4, " the")) nm[ln - 4] = 0; } }   // one kind showing: its name once in the heading
    int fit = (x1 - text_w(F0, "$00000") - 12 - text_w(F0, "+000%") - 10 - x0) / F0->w;   // a long name is cut short before the marks
    if (owned_count(it) || it->gone) fit = (x1 - text_w(F0, "You Have It") - 6 - x0) / F0->w;
    if (fit > 0 && fit < (int)sizeof nm && (int)strlen(nm) > fit) nm[fit] = 0;
    text(F0, nm, x0, y, on || it->rare ? GOLD : WHITE);
    int p = buy_at(it, &st_cur, t_day);
    if (owned_count(it)) { text(F0, "You Have It", x1 - text_w(F0, "You Have It"), y, DIM); return; }   // one of each
    if (it->gone) { const char *g = it->gone == 2 ? "Ran Off" : "Blown Up"; text(F0, g, x1 - text_w(F0, g), y, rgb565(230, 120, 110)); return; }
    snprintf(b, sizeof b, "$%d", p);
    int px = x1 - text_w(F0, "$00000");
    text(F0, b, x1 - text_w(F0, b), y, coins >= p ? rgb565(150, 230, 150) : rgb565(220, 110, 100));
    int py = buy_at(it, &st_cur, t_day - 1);   // a small arrow when the price changed since yesterday
    if (p != py) tri_mark(px - 6, y + 3, p > py, p > py ? rgb565(230, 120, 110) : rgb565(150, 230, 150));
    int best = -1, bv = 0;   // the kind of town that pays most for it, as a dot in its color, and how much more than the price here
    for (int z = 0; z < ZN_N; z++) if (tv_has[z] && tv_km[z] >= 0.05f) { int v = sell_price(it, &tv_site[z]); if (v > bv) { bv = v; best = z; } }
    if (best >= 0 && p > 0) {
        snprintf(b, sizeof b, "%+d%%", (bv - p) * 100 / p);
        int gx = px - 12 - text_w(F0, "+000%");
        rgb_t zc = ZONE_COL[best];
        fill_rect(gx - 7, y + 3, gx - 3, y + 7, rgb565(CR(zc), CG(zc), CB(zc)));
        text(F0, b, gx, y, bv > p ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
    }
}
static void gold_frame(int x0, int y0, int x1, int y1) {   // the gold edge round a rare find
    for (int k = 0; k < 2; k++) { draw_line(x0 + k, y0 + k, x1 - k, y0 + k, GOLD); draw_line(x0 + k, y1 - k, x1 - k, y1 - k, GOLD); draw_line(x0 + k, y0 + k, x0 + k, y1 - k, GOLD); draw_line(x1 - k, y0 + k, x1 - k, y1 - k, GOLD); }
}
static uint16_t gain_col(int price, int cost) { return cost <= 0 ? WHITE : price > cost ? rgb565(150, 230, 150) : price < cost ? rgb565(230, 120, 110) : WHITE; }   // green for a profit, red for a loss
// The Sell list runs best profit first, things bought on this visit at the top. sell_ix turns a row into its place in the collection
static int sell_ord[NCOLL];
static int sell_gain(int i) { const Item *it = &coll[i]; return it->ret ? 1 << 30 : sl_sort ? sell_at(it, &st_cur, t_day) - (it->paid > 0 ? it->paid : 0) : sell_at(it, &st_cur, t_day); }   // things bought this visit stay on top
static bool sl_in(const Item *it) { return (sl_cat < 0 || it->cat == sl_cat) && (sl_sub < 0 || it->type == sl_ty[sl_sub]); }
static void sell_sort(void) {   // the things in the chosen group only
    static int key[NCOLL];
    nsell = 0;
    for (int i = 0; i < ncoll; i++) if (sl_in(&coll[i])) { key[nsell] = sell_gain(i); sell_ord[nsell++] = i; }
    for (int i = 1; i < nsell; i++) { int k = sell_ord[i], g = key[i], j = i - 1; while (j >= 0 && (key[j] < g || (key[j] == g && same_price(&coll[sell_ord[j]], &coll[k]) > 0))) { sell_ord[j + 1] = sell_ord[j]; key[j + 1] = key[j]; j--; } sell_ord[j + 1] = k; key[j + 1] = g; }
}
static int sell_ix(int r) { return r >= 0 && r < nsell ? sell_ord[r] : 0; }
static void row_sell(int r, int x0, int x1, int y, bool on) {   // a thing: its name, what you paid, and what this store pays, green for a profit and red for a loss
    int i = sell_ix(r);
    char b[24], nm[28];
    int p = coll[i].ret ? coll[i].paid : sell_at(&coll[i], &st_cur, t_day), xd = x1 - SC_W;
    if (coll[i].rare) gold_frame(x0 - 3, y - 2, x1 + 3, y + 11);
    snprintf(nm, sizeof nm, "%s", coll[i].name);
    if (sl_sub >= 0) { const char *kn = kind_nm(coll[i].type); size_t ln = strlen(nm), lk = strlen(kn); if (ln > lk + 1 && !strcmp(nm + ln - lk, kn) && nm[ln - lk - 1] == ' ') nm[ln - lk - 1] = 0; ln = strlen(nm); if (ln > 4 && !strcmp(nm + ln - 4, " the")) nm[ln - 4] = 0; }   // one kind showing: its name once in the heading, not on every row
    int fit = (xd - text_w(F0, "$0.0k") - 6 - x0) / F0->w; if (fit > 0 && fit < (int)sizeof nm && (int)strlen(nm) > fit) nm[fit] = 0;
    text(F0, nm, x0, y, on ? GOLD : WHITE);
    if (coll[i].ret) { money_short(b, sizeof b, coll[i].paid); text(F0, b, xd - text_w(F0, b), y, WHITE); text(F0, "Undo", x1 - text_w(F0, "Undo"), y, WHITE); return; }
    if (coll[i].paid > 0) { money_short(b, sizeof b, coll[i].paid); text(F0, b, xd - text_w(F0, b), y, WHITE); } else text(F0, "-", xd - text_w(F0, "-"), y, DIM);
    money_short(b, sizeof b, p); text(F0, b, x1 - text_w(F0, b), y, gain_col(p, coll[i].paid));
}
// one item large: its name on top, its price, and on the right what it is worth at the nearest store of each kind of town
static void draw_look(void) {
    char b[64];
    Item *tmp[200];
    int n = cl_look ? ncoll : st_lv == 3 ? sub_items(tmp) : (sell_sort(), nsell), *s = cl_look ? &cl_sel : &st_sel[3];
    if (*s >= n) *s = n ? n - 1 : 0;
    bool buying = st_lv == 3 && !st_card && !cl_look;
    const Item *it = cl_look ? (n ? &coll[*s] : NULL) : st_card == 2 ? &st_sale : st_just >= 0 && st_just < ncoll ? &coll[st_just] : !n ? NULL : st_lv == 3 ? tmp[*s] : (sell_sort(), &coll[sell_ix(*s)]);
    prev_it = it;
    if (!it) return;
    if (it->rare) gold_frame(4, 34, RW * 55 / 100, RH - 18);   // a rare find sits in a gold frame
    if (st_view == 2) { text_c(F0, KEY_HINTS ? "Esc Back" : "B Back", RW / 2, RH - 12, DIM); return; }   // the item alone
    int cx = RW * 30 / 100;
    snprintf(b, sizeof b, "%s", cash_s(coins));
    text(F0, b, RW - 4 - text_w(F0, b), 3, rgb565(150, 230, 150));
    const a11_font_t *nf = text_w(F1, it->name) < cx * 2 - 8 ? F1 : F0;   // a long name in the small letters so it never runs off the left
    text_c(nf, it->name, cx, 4, WHITE);
    int y = nf == F1 ? 22 : 16, cost;
    if (st_card) {   // just bought or sold: what happened, then the two choices
        cost = it->paid;
        if (st_card == 1) { snprintf(b, sizeof b, "Bought for $%d", (int)it->paid); text_c(F0, b, cx, y, rgb565(150, 230, 150)); }
        else {
            snprintf(b, sizeof b, "Sold for $%d", st_sale_p); text_c(F0, b, cx, y, rgb565(150, 230, 150));
            if (it->paid > 0) { int g = st_sale_p - (int)it->paid; snprintf(b, sizeof b, g >= 0 ? "Profit $%d, %d%%" : "Loss $%d, %d%%", g >= 0 ? g : -g, (int)lroundf((g >= 0 ? g : -g) * 100.0f / it->paid)); text_c(F0, b, cx, y + 12, gain_col(st_sale_p, it->paid)); }
        }
        snprintf(b, sizeof b, "You Have %s Now", cash_s(coins)); text_c(F0, b, cx, y + (st_card == 2 && it->paid > 0 ? 24 : 12), DIM);
        static const char *const CH[2][2] = {{"Keep It", "Undo Buy"}, {"Done", "Undo Sale"}};
        for (int r = 0; r < 2; r++) {
            int ry = RH - 58 + r * 16, w = RW * 22 / 100;
            if (r == st_card_sel) gloss_rect(cx - w, ry - 1, cx + w, ry + 12, sel_bar());
            text_c(F0, CH[st_card - 1][r], cx, ry, r == st_card_sel ? GOLD : WHITE);
        }
    } else if (buying) {
        cost = buy_at(it, &st_cur, t_day);
        if (owned_count(it)) { text_c(F0, "You Have It", cx, y, rgb565(150, 230, 150)); text_c(F0, "One of each thing.", cx, y + 12, DIM); }
        else {
            snprintf(b, sizeof b, "$%d", cost); text_c(F0, b, cx, y, coins >= cost ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
            if (coins >= cost) snprintf(b, sizeof b, "Leaves You $%d", coins - cost); else snprintf(b, sizeof b, "Needs $%d More", cost - coins);
            text_c(F0, b, cx, y + 12, coins >= cost ? DIM : rgb565(230, 120, 110));
        }
    } else {
        cost = it->paid;
        bool ret = it->ret && !cl_look;
        int p = ret ? (int)it->paid : sell_at(it, &st_cur, t_day);
        if (ret) { snprintf(b, sizeof b, "Undo Buy for $%d", p); text_c(F0, b, cx, y, WHITE); text_c(F0, "Bought on this visit.", cx, y + 12, DIM); }
        else {
            snprintf(b, sizeof b, cl_far ? "Nearest Store Pays $%d" : "Sells Here for $%d", p); text_c(F0, b, cx, y, WHITE);
            if (it->paid > 0) {
                int g = p - (int)it->paid;
                snprintf(b, sizeof b, g >= 0 ? "Paid $%d, Profit $%d, %d%%" : "Paid $%d, Loss $%d, %d%%", (int)it->paid, g >= 0 ? g : -g, (int)lroundf((g >= 0 ? g : -g) * 100.0f / it->paid));
                text_c(F0, b, cx, y + 12, gain_col(p, it->paid));
            } else text_c(F0, "Paid Not Known", cx, y + 12, DIM);
        }
    }
    // worth in each town
    int x0 = RW * 57 / 100, x1 = RW - 6, ty = 40, best = -1, bp = 0;
    for (int z = 0; z < ZN_N; z++) if (tv_has[z]) { int p = tv_km[z] < 0.05f ? sell_at(it, &st_cur, t_day) : sell_price(it, &tv_site[z]); if (p > bp) { bp = p; best = z; } }
    // the towns in order: nearest first, or best worth first. O or Y switches
    int ord[ZN_N], wv[ZN_N];
    for (int z = 0; z < ZN_N; z++) { ord[z] = z; wv[z] = !tv_has[z] ? -1 : tv_km[z] < 0.05f ? sell_at(it, &st_cur, t_day) : sell_price(it, &tv_site[z]); }
    for (int i = 1; i < ZN_N; i++) for (int j = i; j > 0; j--) {
        int a = ord[j - 1], c = ord[j];
        bool sw = !tv_has[a] && tv_has[c] ? true : !tv_has[c] ? false : tv_sort ? wv[c] > wv[a] : tv_km[c] < tv_km[a];
        if (!sw) break;
        ord[j - 1] = c; ord[j] = a;
    }
    text(F0, tv_sort ? "Town, Best" : "Town, Nearest", x0, ty - 14, DIM); text(F0, "Worth", x1 - text_w(F0, "Worth"), ty - 14, DIM);
    for (int r = 0; r < ZN_N; r++) {
        int z = ord[r];
        rgb_t zc = ZONE_COL[z];
        char tn[24];
        snprintf(tn, sizeof tn, "%s", tv_has[z] ? town_name(tv_site[z].x, tv_site[z].z) : ZONE_NAME[z]);
        char km[12];   // how far that town's store is from here
        if (!tv_has[z]) km[0] = 0; else if (tv_km[z] < 0.05f) snprintf(km, sizeof km, cl_far ? "Near" : "Here"); else snprintf(km, sizeof km, u_far(tv_km[z]) < 9.95f ? "%.1f" : "%.0f", u_far(tv_km[z]));
        int kx = x1 - text_w(F0, "$00000") - 4 - text_w(F0, "Here");
        (void)0;
        int fit = (kx - x0 - 4) / F0->w;
        if (fit > 0 && fit < (int)sizeof tn && (int)strlen(tn) > fit) tn[fit] = 0;   // a long name is cut short before the distance
        text(F0, tn, x0, ty + r * 12, rgb565(CR(zc), CG(zc), CB(zc)));
        if (!tv_has[z]) { text(F0, "-", x1 - text_w(F0, "-"), ty + r * 12, DIM); continue; }
        text(F0, km, kx + text_w(F0, "Here") - text_w(F0, km), ty + r * 12, DIM);
        int p = tv_km[z] < 0.05f ? sell_at(it, &st_cur, t_day) : sell_price(it, &tv_site[z]);   // here with today's event, the others as usual
        snprintf(b, sizeof b, "$%d", p);
        text(F0, b, x1 - text_w(F0, b), ty + r * 12, z == best ? GOLD : gain_col(p, cost));
    }
    if (best >= 0) {
        if (tv_km[best] < 0.05f) text(F0, cl_far ? "Best at Nearest Store" : "Best Here", x0, ty + ZN_N * 12 + 4, GOLD);
        else { snprintf(b, sizeof b, "Best %.1f %s Away", u_far(tv_km[best]), u_fn()); text(F0, b, x0, ty + ZN_N * 12 + 4, GOLD); }
    }
    {   // price history: what this store asked or paid on each of the last 7 days, the two ends priced, what was paid as a line
        int ph[7], lo = 1 << 30, hi = 0, gy = ty + ZN_N * 12 + 28, gh = 22, bw = (x1 - x0) / 7, paid = buying ? 0 : (int)it->paid;
        for (int d = 0; d < 7; d++) { int day = t_day - 6 + d; ph[d] = buying ? buy_at(it, &st_cur, day) : sell_at(it, &st_cur, day); if (ph[d] < lo) lo = ph[d]; if (ph[d] > hi) hi = ph[d]; }
        text(F0, buying ? "Price Here, Last 7 Days" : cl_far ? "Nearest Store, Last 7 Days" : "Pays Here, Last 7 Days", x0, gy - 13, DIM);
        int top = hi, bot = lo, base = bot - (top - bot) / 3 - 1, by = gy + 10;   // scaled to the week, so a far off paid price never squashes the bars
        #define PH_Y(v) (by + gh - 3 - (int)((float)((v) - base) / (float)(top - base) * (gh - 3)))
        for (int d = 0; d < 7; d++) fill_rect(x0 + d * bw + 1, PH_Y(ph[d]), x0 + d * bw + bw - 2, by + gh, d == 6 ? GOLD : rgb565(120, 130, 150));
        snprintf(b, sizeof b, "$%d", ph[0]); text(F0, b, x0, PH_Y(ph[0]) - 10, DIM);
        snprintf(b, sizeof b, "$%d", ph[6]); text(F0, b, x1 - text_w(F0, b), PH_Y(ph[6]) - 10, GOLD);
        if (paid >= base && paid <= hi) {   // what was paid, dashed across, when it falls inside the week's range
            int py = PH_Y(paid);
            for (int x = x0; x < x1; x += 4) fill_rect(x, py, x + 2, py + 1, WHITE);
        }
        #undef PH_Y
        text(F0, "Week Ago", x0, by + gh + 2, DIM);
        text(F0, "Today", x1 - text_w(F0, "Today"), by + gh + 2, GOLD);
        int ch = ph[0] ? (ph[6] - ph[0]) * 100 / ph[0] : 0;
        if (hi == lo) snprintf(b, sizeof b, "Steady");
        else if (ch == 0) snprintf(b, sizeof b, "No Change");
        else snprintf(b, sizeof b, "%s %d%%", ch > 0 ? "Up" : "Down", ch > 0 ? ch : -ch);
        bool good = buying ? ch < 0 : ch > 0;   // cheaper is good news when buying, dearer when selling
        text(F0, b, x0, by + gh + 14, hi == lo || !ch ? DIM : good ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
        if (paid > 0) { snprintf(b, sizeof b, "Paid $%d", paid); text(F0, b, x1 - text_w(F0, b), by + gh + 14, WHITE); }
    }
    const char *h;
    const char *act = st_lv == 3 ? (owned_count(it) ? NULL : "Buy") : it->ret ? "Undo Buy" : "Sell";
    char hb[80];
    if (cl_look) h = KEY_HINTS ? "Esc Back   Up Down Next   V Alone   O Sort" : "B Back   Up Down Next   X Alone   Y Sort";
    else if (st_card) h = KEY_HINTS ? (st_card == 1 ? "Enter Chooses   Esc Keeps It" : "Enter Chooses   Esc Done") : (st_card == 1 ? "A Chooses   B Keeps It" : "A Chooses   B Done");
    else {
        if (!act) snprintf(hb, sizeof hb, KEY_HINTS ? "Esc Back   V Alone   O Sort   W S Tilt   A D Zoom" : "B Back   X Alone   Y Sort   L R Tilt and Zoom");
        else if (KEY_HINTS) snprintf(hb, sizeof hb, "Enter %s   Esc Back   V Alone   O Sort", act);
        else snprintf(hb, sizeof hb, "A %s   B Back   X Alone   Y Sort", act);
        h = hb;
    }
    text_c(F0, h, RW / 2, RH - 12, DIM);
}
static void draw_bundle(void);
static void draw_store_page(void);
static void draw_store(void) { draw_store_page(); if (leave_ask) leave_draw(); }
static void draw_store_page(void) {
    int pw = RW * 62 / 100;   // the list on the left, the item on the right
    pv_full = (st_lv == 3 && st_rows() > 0) || (st_lv == 4 && st_rows() > 0) || pv_look();
    if (pv_look()) { draw_look(); return; }
    if (st_bundle) { draw_bundle(); return; }
#ifdef SDLGL
    if (!pv_full) darken(0, 0, RW, RH);   // with an item showing, the 3D view dims the world behind it instead
#else
    darken(0, 0, RW, RH);
#endif
    char b[48];
    rgb_t zc = ZONE_COL[st_cur.zone];
    uint16_t zcol = rgb565(CR(zc), CG(zc), CB(zc));
    snprintf(b, sizeof b, "%s", store_name(st_cur.x, st_cur.z));
    text_c(text_w(F1, b) < pw - 4 ? F1 : F0, b, pw / 2, 4, zcol);
    snprintf(b, sizeof b, "%s", cash_s(coins));
    text(F0, b, RW - 4 - text_w(F0, b), 3, rgb565(150, 230, 150));
    int x0 = 10, x1 = st_lv == 1 || st_lv == 2 || st_lv == 6 || st_lv == 7 || st_lv == 8 ? RW - 10 : pw - 8, y0 = 34, vis = (RH - y0 - 30) / 12;   // the kind lists use the whole width for the price columns
    prev_it = NULL;
    if (st_lv == 0) {
        snprintf(b, sizeof b, "In %s, %s", town_name(st_cur.x, st_cur.z), ZONE_NAME[st_cur.zone]);
        text(F0, b, x0, 20, DIM);
        static const char *const H[FR_LEAVE + 1] = {"Buy", "Sell", "Inventory", "Sets and Ledger", "Rumors Heard", "Give", "Fill Up Gas", "Fix the Car", "Leave"};
        int fr[FR_LEAVE + 1], fn = front_rows(fr);
        for (int r = 0; r < fn; r++) {
            int y = y0 + r * 14; if (r == st_sel[0]) gloss_rect(x0 - 3, y, x1 + 3, y + 12, sel_bar());
            const char *h = H[fr[r]];
            if (fr[r] == FR_GAS) { if (fuel_lvl() >= 0.995f) snprintf(b, sizeof b, "Gas Tank Full"); else snprintf(b, sizeof b, "Fill Up Gas, $%d", gas_cost(&st_cur)); h = b; }
            if (fr[r] == FR_FIX) { int fc = fix_cost(&st_cur); if (fc <= 0) snprintf(b, sizeof b, "Car in Good Shape"); else snprintf(b, sizeof b, "Fix the Car, $%d", fc); h = b; }
            text(F0, h, x0, y, r == st_sel[0] ? GOLD : WHITE);
        }
        int yy = y0 + fn * 14 + 6;
        TownEv e = town_ev(&st_cur, t_day);
        if (e.kind) { char eb[64]; ev_text(e, eb, sizeof eb); text(F0, "Today Here", x0, yy, GOLD); text(F0, eb, x0, yy + 12, e.kind == EV_SLOW ? rgb565(230, 120, 110) : rgb565(150, 230, 150)); yy += 30; }
        int z; TownEv re;
        char eb[64], rb[80];
        if (rumor_at(&st_cur, t_day, &z, &re)) {   // a show or sale in another town today
            ev_text(re, eb, sizeof eb);
            snprintf(rb, sizeof rb, "Rumor, %s, %.1f %s", town_name(tv_site[z].x, tv_site[z].z), u_far(tv_km[z]), u_fn());
            text(F0, rb, x0, yy, GOLD); text(F0, eb, x0, yy + 12, WHITE); yy += 28;
        } else { text(F0, "No rumors today.", x0, yy, DIM); yy += 16; }
        if (want_lead(&st_cur, t_day, &z, &re)) {   // a town that wants things from here: buy here, sell there
            ev_text(re, eb, sizeof eb);
            snprintf(rb, sizeof rb, "%s, %.1f %s", town_name(tv_site[z].x, tv_site[z].z), u_far(tv_km[z]), u_fn());
            text(F0, rb, x0, yy, GOLD); text(F0, eb, x0, yy + 12, WHITE); yy += 28;
        }
        {   // what your own trading here did to its prices, the biggest one
            mk_load();
            const Mkt *bm = NULL; float bv = 0.99f; bool bsold = false;
            for (int i = 0; i < mk_thenn; i++) if (mk_then[i].key == st_cur.key) {
                float f = mk_fade(t_day - mk_then[i].day), so = mk_then[i].sold * f, bo = mk_then[i].bought * f;
                if (so > bv) { bv = so; bm = &mk_then[i]; bsold = true; }
                if (bo > bv) { bv = bo; bm = &mk_then[i]; bsold = false; }
            }
            if (bm) {
                int pct = bsold ? (int)(100 - 100 * mk_sell_mul(&st_cur, bm->type) + 0.5f) : (int)(100 * mk_buy_mul(&st_cur, bm->type) - 100 + 0.5f);
                snprintf(rb, sizeof rb, bsold ? "Your %s sales here cut what it pays %d%%." : "Your %s buys here put its price up %d%%.", kind_nm(bm->type), pct);
                if (pct > 0) { text(F0, rb, x0, yy, rgb565(230, 180, 110)); yy += 14; }
            }
        }
        {   // things you have that this store pays more for than any other kind of town nearby
            int nb = 0, first = -1;
            for (int i = 0; i < ncoll; i++) {
                const Item *it = &coll[i];
                if (it->ret) continue;
                int here = sell_at(it, &st_cur, t_day), best = 0;
                for (int q = 0; q < ZN_N; q++) if (tv_has[q] && tv_km[q] >= 0.05f) { int v = sell_price(it, &tv_site[q]); if (v > best) best = v; }
                if (here > best) { if (first < 0) first = i; nb++; }
            }
            if (nb == 1) snprintf(rb, sizeof rb, "Pays the most for your %s.", coll[first].name);
            else if (nb > 1) snprintf(rb, sizeof rb, "Pays the most for %d of your things.", nb);
            if (nb) text(F0, rb, x0, yy, rgb565(150, 230, 150));
        }
    } else if (st_lv == 1) {
        static float rt;   // the cars on the roads change, so the counts here keep up
        if ((rt -= 1.0f / 30) <= 0) { rt = 2; store_catalog(); }
        text(F0, "Buy", x0, 20, DIM); avg_head(x1, 20); avg_tops(false); list_rows(CT_N + 1, st_sel[1], x0, x1, y0, vis, row_cat_e); avg_key(x0, RH - 26);
        int nc = 0, yy = y0 + (CT_N + 1) * 12; for (int j = 0; j < ncat; j++) nc += cat_it[j].cat == CT_CARS;
        if (!nc && st_sel[1] == CT_CARS + 1) { text(F0, "No cars around here right now.", x0, yy + 8, DIM); text(F0, "Cars seen driving near this store", x0, yy + 20, DIM); text(F0, "are for sale here.", x0, yy + 32, DIM); }
    }
    else if (st_lv == 6 || st_lv == 7) {   // Sell: the kinds you have, then the smaller kinds, with what they all fetch here
        text(F0, st_lv == 6 ? "Sell" : CT_NAME[sl_cat], x0, 20, DIM); sell_head(x1, true, 20);
        if (st_lv == 6) list_rows(CT_N + 1, st_sel[6], x0, x1, y0, vis, row_scat);
        else list_rows(nsl, st_sel[7], x0, x1, y0, vis, row_ssub);
        text(F0, "The store does not take prizes.", x0, RH - 26, DIM);
    }
    else if (st_lv == 8) {   // Give: this town's causes, the open tiers, and your Giving score
        int64_t tot; int dn, dt[GV_TIER]; gv_totals(&tot, &dn, dt);
        snprintf(b, sizeof b, "Give in %s", town_name(st_cur.x, st_cur.z));
        text(F0, b, x0, 20, DIM);
        int rc[GV_N], n = gv_rows(rc), ot = gv_open_tiers();
        list_rows(n, st_sel[8], x0, x1, y0, vis - 1, row_give);
        snprintf(b, sizeof b, "Given $%lld, %d Done, %s", (long long)tot, dn, gv_title(tot));
        text(F0, b, x0, RH - 38, GOLD);
        if (ot < GV_TIER) { snprintf(b, sizeof b, "Finish %d more to open bigger causes.", 3 - dt[ot - 1]); text(F0, b, x0, RH - 26, DIM); }
        else text(F0, "Every tier is open.", x0, RH - 26, DIM);
    }
    else if (st_lv == 5) {   // sets and the trade ledger, across the whole page
        int done = settings_get("gr_sets", 0), cx[4] = {92, 136, 196, 262};
        static const char *const K4[4] = {"Car", "Animal", "Building", "Thing"};
        text(F0, "A car, animal, building and thing from one kind of town.", x0, 20, DIM);
        for (int z = 0; z < ZN_N; z++) {
            int y = y0 + z * 12, have = set_have(z);
            rgb_t c3 = ZONE_COL[z];
            text(F0, ZONE_NAME[z], x0, y, rgb565(CR(c3), CG(c3), CB(c3)));
            if (done & (1 << z)) { text(F0, "Done", RW - 8 - text_w(F0, "Done"), y, GOLD); }
            for (int k = 0; k < 4; k++) text(F0, K4[k], cx[k], y, (have >> k) & 1 ? rgb565(150, 230, 150) : rgb565(80, 84, 96));
        }
        int y = y0 + ZN_N * 12;
        snprintf(b, sizeof b, "Every Town, %d of %d", set_towns(), ZN_N);
        text(F0, b, x0, y, WHITE);
        if (done & (1 << ZN_N)) text(F0, "Done", RW - 8 - text_w(F0, "Done"), y, GOLD);
        snprintf(b, sizeof b, "A set pays $%d once, Every Town $%d.", SET_PAY, SET_ALL_PAY);
        text(F0, b, x0, y + 12, DIM);
        lg_load();
        y += 30;
        text(F0, "Trade Ledger", x0, y, GOLD);
        if (!lg_n) text(F0, "Sell something you bought to start it.", x0, y + 12, DIM);
        else {
            snprintf(b, sizeof b, "%d Sold, %s $%d in All", lg_n, lg_total >= 0 ? "Profit" : "Loss", lg_total >= 0 ? lg_total : -lg_total);
            text(F0, b, x0, y + 12, lg_total >= 0 ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
            char nb[48];
            snprintf(nb, sizeof nb, "Best  %s", lg_best_nm); text(F0, nb, x0, y + 24, WHITE);
            snprintf(b, sizeof b, "%s$%d", lg_best >= 0 ? "+" : "-", lg_best >= 0 ? lg_best : -lg_best); text(F0, b, RW - 8 - text_w(F0, b), y + 24, gain_col(lg_best, 0) == WHITE && lg_best > 0 ? rgb565(150, 230, 150) : lg_best >= 0 ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
            snprintf(nb, sizeof nb, "Worst %s", lg_worst_nm); text(F0, nb, x0, y + 36, WHITE);
            snprintf(b, sizeof b, "%s$%d", lg_worst >= 0 ? "+" : "-", lg_worst >= 0 ? lg_worst : -lg_worst); text(F0, b, RW - 8 - text_w(F0, b), y + 36, lg_worst >= 0 ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
        }
    }
    else if (st_lv == 2) { text(F0, CT_NAME[st_cat], x0, 20, DIM); avg_head(x1, 20); avg_tops(true); list_rows(nsub, st_sel[2], x0, x1, y0, vis, row_sub); avg_key(x0, RH - 26); }
    else if (st_lv == 3) {
        int n = sub_items(rows_it);
        if (st_cat < 0) snprintf(b, sizeof b, "Everything, %s", it_sort ? "Best Gain First" : "Priciest First");
        else snprintf(b, sizeof b, "%s, %s, %s", CT_NAME[st_cat], kind_nm(sub_ty[st_sub]), it_sort ? "Best Gain First" : "Priciest First");
        text(F0, b, x0, 20, DIM);
        if (st_sel[3] >= n) st_sel[3] = n ? n - 1 : 0;
        list_rows(n, st_sel[3], x0, x1, y0, vis, row_item);
        if (n) prev_it = rows_it[st_sel[3]];
        else text(F0, "None left of this kind here.", x0, y0, DIM);
    } else {
        sell_sort();
        int np = 0, tot = 0;
        for (int r = 0; r < nsell; r++) { const Item *it = &coll[sell_ix(r)]; if (!it->ret && it->paid > 0) { int g = sell_at(it, &st_cur, t_day) - it->paid; if (g > 0) { np++; tot += g; } } }
        const char *gn = sl_cat < 0 ? "Everything" : sl_sub < 0 ? CT_NAME[sl_cat] : kind_nm(sl_ty[sl_sub]);
        if (np) { snprintf(b, sizeof b, "%s, %d for a profit, $%d", gn, np, tot); text(F0, b, x0, 20, rgb565(150, 230, 150)); }
        else { snprintf(b, sizeof b, "%s, %s", gn, sl_sort ? "Best Profit First" : "Pays Most First"); text(F0, b, x0, 20, DIM); }
        if (nsell) sell_head(x1, false, y0);   // the column names on their own line, the list under them
        if (!nsell) text(F0, "Nothing left to sell here.", x0, y0, DIM);
        else { if (st_sel[3] >= nsell) st_sel[3] = nsell - 1; list_rows(nsell, st_sel[3], x0, x1, y0 + 13, vis - 1, row_sell); prev_it = &coll[sell_ix(st_sel[3])]; }
    }
    if (prev_it && prev_it->rare) gold_frame(pw + 2, 30, RW - 3, RH - 16);
    if (prev_it) { text_c(F0, prev_it->name, pw + (RW - pw) / 2, RH - 36, WHITE); snprintf(b, sizeof b, "From %s", town_name(prev_it->ox, prev_it->oz)); rgb_t c2 = ZONE_COL[prev_it->zone]; text_c(F0, b, pw + (RW - pw) / 2, RH - 24, rgb565(CR(c2), CG(c2), CB(c2))); }
    {   // Enter opens a row, Buy (B, or X on a game pad) buys or sells what the row is: one thing at once, or a whole group after one check
        static const char *const HK[8] = {"Enter Picks   Esc Back", "Enter Opens   B Buy All   Esc Back", "Enter Opens   B Buy All   Esc Back", "Enter Looks   B Buy   Esc Back   O Sort",
                                          "Enter Looks   B Sell   Esc Back   O Sort", "Esc Back", "Enter Opens   B Sell All   Esc Back", "Enter Opens   B Sell All   Esc Back"};
        static const char *const HP[8] = {"", "X Buy All", "X Buy All", "X Buy   Y Sort", "X Sell   Y Sort", "", "X Sell All", "X Sell All"};
        int lv = st_lv < 8 ? st_lv : 0;
        text(F0, KEY_HINTS ? HK[lv] : HP[lv], x0, RH - 12, DIM);
    }
}

// ---------- My Collection: everything bought, where it came from and what it is worth at home
static void row_coll(int i, int x0, int x1, int y, bool on) {
    char b[24];
    rgb_t zc = ZONE_COL[coll[i].zone];
    text(F0, coll[i].name, x0, y, on ? GOLD : WHITE);
    snprintf(b, sizeof b, "%s", town_name(coll[i].ox, coll[i].oz));
    text(F0, b, x1 - text_w(F0, b), y, rgb565(CR(zc), CG(zc), CB(zc)));
}
// Inventory Collection: the same kinds as in a store, each with how many you have and what they fetch, then the smaller kinds,
// then the things. Priced at this store, or away from stores at the nearest one.
static void coll_ref(void) {
    cl_far = page_back != ST_STORE;
    if (!cl_far) return;
    if (!tv_find(pc.p.x, pc.p.z)) return;
    int b = -1; for (int z = 0; z < ZN_N; z++) if (tv_has[z] && (b < 0 || tv_km[z] < tv_km[b])) b = z;
    st_cur = tv_site[b];
    if (tv_km[b] < 0.05f) cl_far = false;   // parked right at it: that is here
    tv_km[b] = 0;   // the nearest store stands for here
}
static void cl_build(void) {   // the smaller kinds of the chosen kind, and the things of the chosen smaller kind, best first
    int lo, hi;
    cl_nsub = 0;
    for (int i = 0; i < ncoll && cl_nsub < 64; i++) if (coll[i].cat == cl_cat) { bool h = false; for (int j = 0; j < cl_nsub; j++) h |= cl_subs[j] == coll[i].type; if (!h) cl_subs[cl_nsub++] = coll[i].type; }
    avg_own = true;
    int k[64]; for (int i = 0; i < cl_nsub; i++) k[i] = avg_price(cl_cat, cl_subs[i], &lo, &hi);
    avg_own = false;
    for (int i = 1; i < cl_nsub; i++) { int t = cl_subs[i], v = k[i], j = i - 1; while (j >= 0 && k[j] < v) { cl_subs[j + 1] = cl_subs[j]; k[j + 1] = k[j]; j--; } cl_subs[j + 1] = t; k[j + 1] = v; }
    cl_n = 0;
    static int kk[NCOLL];
    for (int i = 0; i < ncoll; i++) if (coll[i].cat == cl_cat && coll[i].type == cl_sub) { int w = sell_at(&coll[i], &st_cur, t_day); kk[cl_n] = cl_sort ? w - coll[i].paid : w; cl_map[cl_n++] = i; }
    for (int i = 1; i < cl_n; i++) { int m = cl_map[i], v = kk[i], j = i - 1; while (j >= 0 && kk[j] < v) { cl_map[j + 1] = cl_map[j]; kk[j + 1] = kk[j]; j--; } cl_map[j + 1] = m; kk[j + 1] = v; }
    if (cl_pos >= cl_n) cl_pos = cl_n ? cl_n - 1 : 0;
    if (cl_lv == 2 && cl_n) cl_sel = cl_map[cl_pos];
}
static void row_ocat(int i, int x0, int x1, int y, bool on) {
    int k = 0; for (int j = 0; j < ncoll; j++) k += coll[j].cat == i;
    char b[24]; snprintf(b, sizeof b, "%s", CT_NAME[i]);
    text(F0, b, x0, y, on ? GOLD : k ? WHITE : DIM);
    if (k) { avg_own = true; avg_bar(i, -1, x1, y); avg_own = false; }
    snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM);
}
static void row_osub(int i, int x0, int x1, int y, bool on) {
    int t = cl_subs[i], k = 0; for (int j = 0; j < ncoll; j++) k += coll[j].cat == cl_cat && coll[j].type == t;
    char b[32]; snprintf(b, sizeof b, "%s", t >= IT_CAR ? VK_NAME[(t - IT_CAR) % V_KINDS] : TY_NAME[t]);
    int fit = (avg_bx(x1) - 4 - x0) / F0->w; if (fit > 0 && fit < (int)sizeof b && (int)strlen(b) > fit) b[fit] = 0;
    text(F0, b, x0, y, on ? GOLD : WHITE);
    avg_own = true; avg_bar(cl_cat, t, x1, y); avg_own = false;
    int m = album_looks(t);
    if (m >= 2) { int h = album_have(t); snprintf(b, sizeof b, "%d of %d", h, m); text(F0, b, x1 - text_w(F0, b), y, h >= m ? GOLD : DIM); }
    else { snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM); }
}
static void row_othing(int r, int x0, int x1, int y, bool on) {
    const Item *it = &coll[cl_map[r]];
    char b[28]; snprintf(b, sizeof b, "%s", it->name);
    int w = sell_at(it, &st_cur, t_day);
    char pb[16]; snprintf(pb, sizeof pb, "$%d", w);
    int fit = (x1 - text_w(F0, "$00000") - 8 - x0) / F0->w; if (fit > 0 && fit < (int)sizeof b && (int)strlen(b) > fit) b[fit] = 0;
    text(F0, b, x0, y, on ? GOLD : WHITE);
    text(F0, pb, x1 - text_w(F0, pb), y, gain_col(w, it->paid));
}
static void draw_coll(void) {
    int pw = RW * 62 / 100;
    pv_full = cl_lv == 2 && cl_n > 0;
    if (cl_look && ncoll) { draw_look(); return; }
    if (st_bundle && bd_own) { draw_bundle(); return; }
    cl_look = false;
#ifdef SDLGL
    if (!pv_full) darken(0, 0, RW, RH);
#else
    darken(0, 0, RW, RH);
#endif
    static double ref_ms;
    if (pv_now_ms() - ref_ms > 3000) { ref_ms = pv_now_ms(); coll_ref(); }
    cl_build();
    char b[64];
    inv_tabs_draw();
    prev_it = NULL;
    int x1 = cl_lv == 2 ? pw - 8 : RW - 10, y0 = 34, vis = (RH - y0 - 30) / 12;
    if (!ncoll) { text(F0, "Buy things at any store.", 10, 34, DIM); if (KEY_HINTS) text(F0, "Esc Back", 10, RH - 12, DIM); return; }
    if (cl_lv == 0) {
        int worth = 0; for (int i = 0; i < ncoll; i++) worth += sell_at(&coll[i], &st_cur, t_day);
        snprintf(b, sizeof b, cl_far ? "%d things, nearest store pays $%d" : "%d things, this store pays $%d", ncoll, worth);
        text(F0, b, 10, 20, DIM);
        avg_own = true; avg_tops(false); avg_own = false;
        cl_cat = cl_rows_sel[0] % CT_N;
        avg_head(x1, y0 - 12);
        list_rows(CT_N, cl_rows_sel[0], 10, x1, y0 + 2, vis, row_ocat);
    } else if (cl_lv == 1) {
        snprintf(b, sizeof b, "%s", CT_NAME[cl_cat]); text(F0, b, 10, 20, DIM);
        avg_own = true; avg_tops(true); avg_own = false;
        int *ss = &cl_rows_sel[1]; if (*ss >= cl_nsub) *ss = cl_nsub ? cl_nsub - 1 : 0; if (cl_nsub) cl_sub = cl_subs[*ss];
        avg_wide = true; avg_head(x1, y0 - 12);
        list_rows(cl_nsub, *ss, 10, x1, y0 + 2, vis, row_osub); avg_wide = false;
    } else {
        const char *kn = cl_sub >= IT_CAR ? VK_NAME[(cl_sub - IT_CAR) % V_KINDS] : TY_NAME[cl_sub];
        snprintf(b, sizeof b, "%s, %s, %s", CT_NAME[cl_cat], kn, cl_sort ? "Best Profit First" : "Best Worth First"); text(F0, b, 10, 20, DIM);
        if (cl_n) { list_rows(cl_n, cl_pos, 10, x1, y0, vis, row_othing); prev_it = &coll[cl_map[cl_pos]]; }
    }
    if (prev_it) text_c(F0, prev_it->name, pw + (RW - pw) / 2, RH - 36, WHITE);
    if (cl_menu >= 0) {   // the choices for a car, over the list
        static const char *const CM[3] = {"See Worth", "Drive", "Change Look"};
        int x0 = pw / 2 - 50, yy = RH / 2 - 22;
        fill_rect(x0 - 6, yy - 6, x0 + 106, yy + 40, rgb565(12, 12, 18));
        for (int k = 0; k < 3; k++) { if (k == cl_menu) gloss_rect(x0 - 3, yy + k * 12, x0 + 103, yy + k * 12 + 12, sel_bar()); text_c(F0, CM[k], x0 + 50, yy + k * 12, k == cl_menu ? GOLD : WHITE); }
    }
    bool car = cl_lv == 2 && cl_n && coll[cl_sel].type >= IT_CAR;
    if (cl_lv < 2) { text(F0, KEY_HINTS ? "Enter Opens   Esc Back" : "A Opens   B Back", 10, RH - 12, DIM); avg_key(RW - 10 - text_w(F0, "Cheaper") - AVG_BW - 8 - text_w(F0, "Pricier Than Elsewhere"), RH - 26); }
    else if (KEY_HINTS) text(F0, cl_menu >= 0 ? "Enter Chooses   Esc Back" : car ? "Enter Worth, Drive or Change   Esc Back   O Sort" : "Enter Shows Its Worth   Esc Back   O Sort", 10, RH - 12, DIM);
    if (cl_lv == 2 && drive_it == cl_sel && car) text_c(F0, "Driving This One", pw + (RW - pw) / 2, RH - 24, rgb565(150, 230, 150));
}
static char rn_buf[28];
static int rn_cur, rn_for;   // what the name is for: 0 a thing in My Collection, 1 a world file being saved
static void world_file_save_as(const char *name);
static void world_name_next(char *out, size_t n);
static void rename_open_world(void) {   // Save Game: under the name of the game being played, or the next World number. No typed names
    char nm[28];
    world_name_next(nm, sizeof nm);
    world_file_save_as(nm);
}
static void rename_done(bool keep) {
    SDL_StopTextInput();
    while (rn_cur > 0 && strlen(rn_buf) && rn_buf[strlen(rn_buf) - 1] == ' ') rn_buf[strlen(rn_buf) - 1] = 0;   // no trailing spaces
    if (rn_for == 1) { state = ST_WORLD; if (keep && rn_buf[0]) world_file_save_as(rn_buf); return; }
    state = ST_COLL;
}
static void rename_text(const char *t) {   // typed on a keyboard
    for (; *t; t++) {
        char ch = *t;
        if (ch < 32 || ch > 126 || (int)strlen(rn_buf) >= (int)sizeof rn_buf - 1) continue;
        memmove(rn_buf + rn_cur + 1, rn_buf + rn_cur, strlen(rn_buf + rn_cur) + 1);
        rn_buf[rn_cur++] = ch;
    }
}
static const char RN_CH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'-";
static void rename_key(uint16_t c) {   // Up and Down change the letter at the cursor, Left and Right move it, for a handheld
    int len = (int)strlen(rn_buf);
    if (c == K_ENTER) rename_done(true);
    else if (c == K_ESC) rename_done(false);
    else if (c == K_BKSP && rn_cur > 0) { memmove(rn_buf + rn_cur - 1, rn_buf + rn_cur, (size_t)(len - rn_cur + 1)); rn_cur--; }
    else if (c == K_LEFT && rn_cur > 0) rn_cur--;
    else if (c == K_RIGHT) { if (rn_cur < len) rn_cur++; else if (len < (int)sizeof rn_buf - 1) { rn_buf[len] = ' '; rn_buf[len + 1] = 0; rn_cur++; } }
    else if (c == K_UP || c == K_DOWN) {
        if (rn_cur >= len) { if (len >= (int)sizeof rn_buf - 1) return; rn_buf[len] = ' '; rn_buf[len + 1] = 0; }
        const char *p = strchr(RN_CH, rn_buf[rn_cur]);
        int i = p ? (int)(p - RN_CH) : 0, n = (int)sizeof RN_CH - 1;
        rn_buf[rn_cur] = RN_CH[(i + (c == K_UP ? 1 : -1) + n) % n];
    }
}
static void draw_rename(void) {
    darken(0, 0, RW, RH);
    text_c(F1, rn_for == 1 ? "Name This World" : "Rename", RW / 2, 4, GOLD);
    int w = text_w(F0, rn_buf), x = RW / 2 - w / 2, y = RH / 2 - 10;
    gloss_rect(x - 8, y - 3, x + w + 12, y + 14, sel_bar());
    text(F0, rn_buf, x, y, WHITE);
    char pre[28];
    snprintf(pre, sizeof pre, "%.*s", rn_cur, rn_buf);
    int cx = x + text_w(F0, pre);
    if (((int)(game_t * 3)) & 1 || true) fill_rect(cx, y + 10, cx + 6, y + 11, GOLD);
    text_c(F0, "Type, or Up and Down change the letter.", RW / 2, y + 26, DIM);
    text_c(F0, "Left and Right move.", RW / 2, y + 38, DIM);
    if (KEY_HINTS) text(F0, rn_for == 1 ? "Enter Saves   Esc Cancels" : "Enter Keeps   Esc Cancels", 10, RH - 12, DIM);
}
static void drive_set(int i);
static void coll_look_open(void) {   // in a store it is priced there, elsewhere at the nearest store
    if (!ncoll) return;
    cl_far = page_back != ST_STORE;
    if (cl_far) {
        if (!tv_find(pc.p.x, pc.p.z)) { pop("No Stores Nearby"); return; }
        int b = -1; for (int z = 0; z < ZN_N; z++) if (tv_has[z] && (b < 0 || tv_km[z] < tv_km[b])) b = z;
        st_cur = tv_site[b];
        if (tv_km[b] < 0.05f) cl_far = false;
        tv_km[b] = 0;   // the nearest store stands for here
    }
    cl_look = true; st_view = 1;
}
static void coll_key(uint16_t c) {
    if (st_bundle && bd_own) { bundle_key(c); return; }
    if (cl_look) {   // one thing large: Up and Down go through the things of that kind, W S tilt, A D zoom, Left and Right turn it
        cl_build();
        if (c == K_V) st_view = st_view == 2 ? 1 : 2;
        if (c == K_O) tv_sort ^= 1;
        else if (c == K_UP && cl_n) { cl_pos = (cl_pos + cl_n - 1) % cl_n; cl_sel = cl_map[cl_pos]; }
        else if (c == K_DOWN && cl_n) { cl_pos = (cl_pos + 1) % cl_n; cl_sel = cl_map[cl_pos]; }
        else if (c == K_ESC || c == K_M) { if (st_view == 2) st_view = 1; else { cl_look = false; st_view = 0; } }
        return;
    }
    c = wasd(c);
    if (cl_menu >= 0) {
        if (c == K_UP) cl_menu = (cl_menu + 2) % 3;
        else if (c == K_DOWN) cl_menu = (cl_menu + 1) % 3;
        else if (c == K_ENTER) {
            int m = cl_menu;
            cl_menu = -1;
            if (m == 0) coll_look_open();
            else if (m == 1) { drive_set(cl_sel); char b[48]; snprintf(b, sizeof b, "Driving %s", coll[cl_sel].name); pop(b); }
            else { drive_set(cl_sel); c_row = 1; car_back = ST_COLL; state = ST_CAR; }
        } else if (c == K_ESC || c == K_M || c == K_LEFT) cl_menu = -1;
        return;
    }
    if (!ncoll) { if (c == K_ESC || c == K_M || c == K_LEFT) state = (state_t)page_back; return; }
    cl_build();
    int n = cl_lv == 0 ? CT_N : cl_lv == 1 ? cl_nsub : cl_n;
    int *sel = cl_lv == 2 ? &cl_pos : &cl_rows_sel[cl_lv];
    if (c == K_UP && n) *sel = (*sel + n - 1) % n;
    else if (c == K_DOWN && n) *sel = (*sel + 1) % n;
    else if (c == K_O && cl_lv == 2) { cl_sort ^= 1; cl_pos = 0; }
    else if (c == K_ENTER || c == K_SPACE || (c == K_RIGHT && cl_lv < 2)) {
        if (cl_lv == 0) { int k = 0; cl_cat = cl_rows_sel[0]; for (int i = 0; i < ncoll; i++) k += coll[i].cat == cl_cat; if (k) { cl_lv = 1; cl_rows_sel[1] = 0; } }
        else if (cl_lv == 1) { if (cl_nsub) { cl_sub = cl_subs[cl_rows_sel[1]]; cl_lv = 2; cl_pos = 0; cl_build(); } }
        else if (cl_n) { cl_sel = cl_map[cl_pos]; if (coll[cl_sel].type >= IT_CAR) cl_menu = 0; else coll_look_open(); }
    }
    else if (c == K_ESC || c == K_M || (c == K_LEFT && cl_lv < 2)) { if (cl_lv > 0) cl_lv--; else state = (state_t)page_back; }
    if (cl_lv == 2 && cl_n) cl_sel = cl_map[cl_pos];
}
// the chosen item, turning in the clear part of the screen
static void draw_pview(void) {
    v3 r = V3(camR[0], camR[1], camR[2]), u = V3(camR[3], camR[4], camR[5]), f = V3(camR[6], camR[7], camR[8]);
    for (int i = 0; i < 16 && pview_first + i < (int)lib_nv[pview_type]; i++) {
        static int same = -1; if (same < 0) same = getenv("GR_POSE") && atoi(getenv("GR_POSE")) == 2;   // test: one look at 16 points of its stride
        int lk = same ? pview_first : pview_first + i;
        const Model *m = pview_hi && lib_hi_nv[pview_type] ? &lib_hi[pview_type][lk] : &lib[pview_type][pview_first + i];
        if (pview_hi && lib_hi_nv[pview_type] && getenv("GR_POSE")) { static Obj fo; fo.id = (uint32_t)i; fo.type = (uint8_t)pview_type; m = anim_pose(&fo, m, pview_type, lk, 9); }   // test: posed as in the world
        float sc = 1.1f / fmaxf(0.3f, fmaxf(m->rad, m->hgt * 0.55f));
        v3 pos = vadd(cam_p, vadd(vmul(f, 14), vadd(vmul(r, ((i % 4) - 1.5f) * 3.6f), vmul(u, (1.5f - i / 4) * 2.6f + 0.2f - m->hgt * sc * 0.5f))));
        float W[9];
        rot_ypr(pview_type == P_PRIZE ? 0.6f : same ? 1.5f : 1.25f, pview_type == P_PRIZE ? 0.25f : same ? 0 : 0.1f, 0, W);
        draw_model(m->p, m->n, W, pos, sc, 9, 0, false);
    }
}
#include <time.h>
static double pv_now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }   // the store preview's own clock
#ifdef SDLGL
static void gl_dim_quad(float w, uint8_t a);
#endif
static bool turn_held(int dir) { bool look = pv_look(); return dir < 0 ? (kdown(K_LEFT) || (!look && kdown(K_A))) : (kdown(K_RIGHT) || (!look && kdown(K_D))); }   // A and D zoom when one item is large
static const uint8_t PAT_KIND[19];
static uint32_t item_txid(const Item *it) { if (it->tex) return it->tex; return hash3((uint32_t)it->type * 256u + it->var, (uint32_t)(int32_t)it->ox, (uint32_t)(int32_t)it->oz) | 2u; }   // each item its own textures, the same in the store and once bought
static void draw_preview(void) {
    conf_draw3d();
    if (pview_first >= 0) { draw_pview(); return; }
    if (!prev_it || (state != ST_STORE && state != ST_COLL)) return;
    const MPart *p; int n; bool real = false;   // real: a free model, its size is in its corners
    if (prev_it->type >= IT_CAR) {   // with the paint and wheels its owner chose
        veh_force_on = true; veh_paint_force = prev_it->paint ? PAINT[(prev_it->paint - 1) % 24] : 0; veh_rim_force = prev_it->rim ? (prev_it->rim - 1) % 6 : -1;
        car_build(prev_it->type - IT_CAR, prev_it->var, prev_it->look);
        veh_force_on = false; veh_paint_force = 0; veh_rim_force = -1;
        p = car_parts; n = car_n; real = prev_it->look != 0;
    }
    else {   // the free model above Detail Low, the same look as in the world
        int t = prev_it->type;
        real = (gx[GX_DETAIL] && lib_hi_nv[t]) || (lib_free0[t] && prev_it->var >= lib_free0[t]);
        bool hi = gx[GX_DETAIL] && lib_hi_nv[t] && !(lib_free0[t] && prev_it->var >= lib_free0[t]);   // a free model building is in the plain list, never the detailed one
        const Model *m = hi ? &lib_hi[t][prev_it->var % lib_hi_nv[t]] : &lib[t][prev_it->var % (lib_nv[t] ? lib_nv[t] : 1)];
        p = m->p; n = m->n;
    }
    // its own clock: the game stands still in a store
    static double pv_ms;
    double ms = pv_now_ms();
    float dtt = pv_ms > 0 ? (float)fmin(0.1, (ms - pv_ms) / 1000.0) : 0;
    pv_ms = ms;
    float tsec = (float)fmod(ms / 1000.0, 3600.0);
    if (prev_it->type >= IT_CAR && V_EMERGENCY((prev_it->type - IT_CAR) % V_KINDS)) beacons(car_parts, car_n, tsec, true);
    // it turns slowly by itself. Left and Right, or A and D, take over while held, and it turns by itself again a little after
    static const Item *pv_last;
    static float pv_ang, pv_idle = 99;
    static bool pv_wait;   // a turn key was already down when this item came up: it must be let go first
    float turn = (turn_held(1) ? 1.0f : 0) - (turn_held(-1) ? 1.0f : 0);
    if (prev_it != pv_last) { pv_last = prev_it; pv_idle = 99; pv_wait = turn != 0; }
    if (turn == 0) pv_wait = false;
    if (turn != 0 && !pv_wait) { pv_ang += turn * 2.2f * dtt; pv_idle = 0; }
    else { pv_idle += dtt; if (pv_idle > 2.5f) pv_ang += 0.45f * dtt * fminf(1, (pv_idle - 2.5f)); }   // eases back into the slow turn
    // its real size, from its parts, so it fills most of the screen whatever it is
    float ex = 0.3f, top = 0.3f;
    if (real) for (int i = 0; i < n; i++) {   // measured from every corner, so a big animal or tree fits the same as a small one
        const Mesh *ms = p[i].m;
        for (int k = 0; k < ms->nv; k++) {
            float vx = ms->v[k * 3] * p[i].s[0], vy = ms->v[k * 3 + 1] * p[i].s[1], vz = ms->v[k * 3 + 2] * p[i].s[2];
            float x = p[i].R[0] * vx + p[i].R[1] * vy + p[i].R[2] * vz + p[i].o[0], y = p[i].R[3] * vx + p[i].R[4] * vy + p[i].R[5] * vz + p[i].o[1], z = p[i].R[6] * vx + p[i].R[7] * vy + p[i].R[8] * vz + p[i].o[2];
            ex = fmaxf(ex, sqrtf(x * x + z * z)); top = fmaxf(top, y);
        }
    }
    else for (int i = 0; i < n; i++) {
        float hx = fmaxf(fabsf(p[i].s[0]), fabsf(p[i].s[2])) * 0.5f, hy = fabsf(p[i].s[1]) * 0.5f;
        float e = sqrtf(p[i].o[0] * p[i].o[0] + p[i].o[2] * p[i].o[2]) + fmaxf(hx * 1.42f, (p[i].R[1] != 0 || p[i].R[3] != 0) ? hy : 0);
        float t = p[i].o[1] + fmaxf(hy, hx);
        if (e > ex) ex = e;
        if (t > top) top = t;
    }
    // where it sits: on the right beside a list, a little left of the middle with the town prices, in the middle alone
    float gx = 0.5f, gy = 0.5f, gk = 1.1f;
    bool look = pv_look();
    if (!look) { gx = 0.81f; gy = 0.52f; gk = 0.6f; }
    else if (st_view == 2) { gx = 0.5f; gy = 0.5f; gk = 1.18f; }
    else { gx = 0.29f; gy = 0.56f; gk = 0.98f; }
    static float px = -1, py, pk, pv_tilt, pv_zoom = 1;
    if (px < 0 || dtt == 0) { px = gx; py = gy; pk = gk; }
    float ease = fminf(1, dtt * 7);
    px += (gx - px) * ease; py += (gy - py) * ease; pk += (gk - pk) * ease;
    if (look) {   // W S or L2 R2 tilt it, A D, minus and equals, or L1 R1 zoom
        float tl = (kdown(K_W) ? 1.0f : 0) - (kdown(K_S) ? 1.0f : 0), zm = (kdown(K_D) || kdown(K_EQUAL) ? 1.0f : 0) - (kdown(K_A) || kdown(K_MINUS) ? 1.0f : 0);
        pv_tilt = clampf(pv_tilt + tl * 1.3f * dtt, -1.2f, 1.2f);
        pv_zoom = clampf(pv_zoom * expf(zm * 1.1f * dtt), 0.5f, 2.2f);
    } else { pv_tilt += (0 - pv_tilt) * ease; pv_zoom += (1 - pv_zoom) * ease; }
    const float R = 5;   // it is made this big around its middle, then placed far enough off to fill the screen
    float D = R * 2 * foc / (0.86f * RH) + R * 0.8f;   // it fills most of the screen height, set back a little so its near side is not blown up
    float kz = pk * (look ? pv_zoom : 1);
    float sc = R / fmaxf(ex, top * 0.5f) * kz;
    v3 r = V3(camR[0], camR[1], camR[2]), u = V3(camR[3], camR[4], camR[5]), f = V3(camR[6], camR[7], camR[8]);
    v3 mid = vadd(cam_p, vadd(vmul(f, D), vadd(vmul(r, (px - 0.5f) * RW * D / foc), vmul(u, -(py - 0.5f) * RH * D / foc))));
    float W[9], Y[9], T[9];
    rot_ypr(pv_ang, 0, 0, Y);
    mat_axis_angle(r, -pv_tilt, T);   // tipped about the screen's side to side line, round its middle
    for (int a = 0; a < 3; a++) for (int b2 = 0; b2 < 3; b2++) W[a * 3 + b2] = T[a * 3] * Y[b2] + T[a * 3 + 1] * Y[3 + b2] + T[a * 3 + 2] * Y[6 + b2];
    v3 pos = vsub(mid, vmul(V3(T[1], T[4], T[7]), top * sc * 0.5f));
#ifdef SDLGL
    bias_add = 2048 * 19;   // drawn as if 20 times nearer, so a wall or building between the camera and the preview never hides it
    if (pv_full) gl_dim_quad(1.0f / (D + R * kz + 1), 190);   // the world behind it dimmed, the item itself stays bright
#endif
    float klr = lt_r, klg = lt_g, klb = lt_b, kne = neon_f, kla = lamp_f;
    lt_r = lt_g = lt_b = 1.05f; neon_f = 0; lamp_f = 0;   // steady display light, the same by day and night
    uint32_t kid = tx_id, kpid = pl_txid; uint8_t kcls = tx_cls, kpat = pl_pat; rgb_t kpc = pl_patc, kc1 = pl_c1, kc2 = pl_c2; bool kskip = tx_skip;
    tx_id = item_txid(prev_it);
    if (prev_it->type >= IT_CAR) {   // its own body textures, or the pattern its owner picked
        tx_cls = TC_VEH; pl_txid = tx_id;
        pl_c1 = pl_c2 = p[0].col;
        for (int i = 0; i < n; i++) { if (p[i].role == 1) pl_c1 = p[i].col; else if (p[i].role == 2) { pl_c2 = p[i].col; break; } }
        pl_pat = PAT_KIND[prev_it->pat % 19]; pl_patc = PAINT[prev_it->patc % 24];
    } else {
        int ty = prev_it->type;
        tx_cls = (ty == P_BLDG || ty == P_GARAGE) ? TC_BLDG : (ty == P_HOUSE || ty == P_BARN) ? TC_HOUSE : (ty == P_ROCK || ty == P_BOULDER) ? TC_ROCK : TC_THING;
        tx_skip = is_animal(ty) || ty == P_PRIZE;
    }
    draw_model(p, n, W, pos, sc, D, 0, false);
    tx_id = kid; pl_txid = kpid; tx_cls = kcls; pl_pat = kpat; pl_patc = kpc; pl_c1 = kc1; pl_c2 = kc2; tx_skip = kskip;
    bias_add = 0;
    lt_r = klr; lt_g = klg; lt_b = klb; neon_f = kne; lamp_f = kla;
}

// ---------- driving a car from My Collection
static const uint8_t PAT_KIND[19] = {0, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 57};
static const char *const PAT_NAME[19] = {"None", "Herringbone", "Honeycomb", "Scales", "Tartan", "Harlequin", "Waves", "Spots", "Rings", "Waffle", "Stars", "Hearts", "Rainbow", "Tie-Dye", "Leopard", "Giraffe", "Cow Spots", "Tiger Stripes", "Feathers"};
static Item *drive_item(void) { return drive_it == -2 ? &design_it : drive_it >= 0 && drive_it < ncoll && coll[drive_it].type >= IT_CAR ? &coll[drive_it] : NULL; }
static bool owned_car_build(void) {
    Item *it = drive_item();
    if (!it) return false;
    int kind = (it->type - IT_CAR) % V_KINDS;
    uint32_t keep = rng; int ks = cur_sch;
    rng = hash3((uint32_t)kind, it->var, 7771u) | 1u; cur_sch = it->var % NSCH;
    veh_force_on = true; veh_paint_force = it->paint ? PAINT[(it->paint - 1) % 24] : 0; veh_rim_force = it->rim ? (it->rim - 1) % 6 : -1;
    Dims d;
    mset(pcar, 48);
    veh_look = it->look;
    build_vehicle(kind, &d);
    veh_look = 0;
    pcn = cmn;
    veh_force_on = false; veh_paint_force = 0; veh_rim_force = -1;
    rng = keep; cur_sch = ks;
    pl_c1 = pcar[0].col; pl_c2 = pcar[0].col;   // the body, and the cab or second color if it has one
    for (int i = 0; i < pcn; i++) { if (pcar[i].role == 1) pl_c1 = pcar[i].col; else if (pcar[i].role == 2) { pl_c2 = pcar[i].col; break; } }
    if (V_EMERGENCY(kind) && pcn > 1 && pl_c2 == pl_c1) pl_c2 = pcar[1].col;
    pl_pat = PAT_KIND[it->pat % 19]; pl_patc = PAINT[it->patc % 24];
    pl_txid = item_txid(it);
    pl_emerg = V_EMERGENCY(kind);
    float big = d.hl / 2.3f;
    cdim.hl = d.hl; cdim.hw = d.hw; cdim.hh = d.hh;
    cdim.eye_y = fminf(d.hh * 0.78f, 2.6f); cdim.eye_z = d.hl * (big > 1.6f ? 0.55f : 0.1f); cdim.eye_x = -d.hw * 0.42f;   // trucks and buses sit the driver up front
    cdim.top = VK_PERF[kind][0]; cdim.accel = VK_PERF[kind][1]; cdim.grip = VK_PERF[kind][2];
    return true;
}
static bool pc_lights_on(void) { Item *it = drive_item(); return it && pl_emerg && it->lights; }
static void drive_set(int i) {   // i: a My Collection row, or -1 for the garage car
    drive_it = i;
    settings_set("gr_drive", drive_it + 1);
    build_player();
}

// ---------- the Car page: the garage car, or a car from My Collection, and how it looks
static int car_list(int *out) {   // the four garage cars, then each car in My Collection
    int n = 0;
    if (drive_it == -2) out[n++] = -100;   // the one from Saved Cars being driven
    for (int i = 0; i < 4; i++) out[n++] = -1 - i;
    for (int i = 0; i < ncoll && n < 64; i++) if (coll[i].type >= IT_CAR) out[n++] = i;
    return n;
}
static void car_row_text(int r, char *b, size_t n) {
    Item *it = drive_item();
    switch (r) {
    case 0: snprintf(b, n, "%s", it ? it->name : CAR_NAME[spec.model % 4]); break;
    case 1: snprintf(b, n, "%s", it ? (it->paint ? PAINT_NAME[(it->paint - 1) % 24] : "Original") : PAINT_NAME[spec.paint % 24]); break;
    case 2: snprintf(b, n, "%s", it ? (it->rim ? RIM_NAME[(it->rim - 1) % 6] : "Original") : RIM_NAME[spec.rim % 6]); break;
    case 3: snprintf(b, n, "%s", it ? "Garage Cars Only" : WING_NAME[spec.wing % 3]); break;
    case 4: snprintf(b, n, "%s", it ? "Garage Cars Only" : STRIPE_NAME[spec.stripe % 6]); break;
    case 5: snprintf(b, n, "%s", PAT_NAME[(it ? it->pat : spec_pat) % 19]); break;
    case 6: snprintf(b, n, "%s", PAINT_NAME[(it ? it->patc : spec_patc) % 24]); break;
    default: snprintf(b, n, "%s", !pl_emerg ? "Emergency Cars Only" : it->lights ? "On" : "Off"); break;
    }
}
static rgb_t car_row_color(int r, bool *has) {
    const Item *it = drive_item();
    *has = r == 1 ? !it || it->paint : r == 6 && (it ? it->pat : spec_pat);
    return PAINT[(r == 1 ? (it ? it->paint + 23 : spec.paint) : (it ? it->patc : spec_patc)) % 24];
}
static void garage_step(int dir) {
    Item *it = drive_item();
    if (c_row == 0) {   // the next car, garage cars first, then My Collection
        int L[64], n = car_list(L), cur = 0;
        for (int k = 0; k < n; k++) if ((it && drive_it >= 0 && L[k] == drive_it) || (drive_it == -2 && L[k] == -100) || (!it && L[k] == -1 - spec.model % 4)) cur = k;
        int nx = L[(cur + dir + n) % n];
        if (nx == -100) return;
        if (nx < 0) { spec.model = -1 - nx; spec_save(); drive_set(-1); } else drive_set(nx);
        return;
    }
    if (it) {
        if (c_row == 1) { for (int k = 0; k < 25; k++) { it->paint = (uint8_t)((it->paint + dir + 25) % 25); if (!it->paint || is_unlocked(0, it->paint - 1)) break; } }
        else if (c_row == 2) { for (int k = 0; k < 7; k++) { it->rim = (uint8_t)((it->rim + dir + 7) % 7); if (!it->rim || is_unlocked(1, it->rim - 1)) break; } }
        else if (c_row == 5) it->pat = (uint8_t)((it->pat + dir + 19) % 19);
        else if (c_row == 6) it->patc = (uint8_t)((it->patc + dir + 24) % 24);
        else if (c_row == 7 && pl_emerg) it->lights = !it->lights;
        else return;
        if (drive_it == -2) { item_name(it); design_save(); } else coll_save();
        build_player();
        return;
    }
    if (c_row >= 1 && c_row <= 4) {
        int *v = opt_ref(c_row), n = opt_count(c_row);
        for (int k = 0; k < n; k++) { *v = (*v + dir + n) % n; if (opt_ok(c_row, *v)) break; }
        spec_save();
    } else if (c_row == 5) { spec_pat = (spec_pat + dir + 19) % 19; settings_set("gr_pat", spec_pat); }
    else if (c_row == 6) { spec_patc = (spec_patc + dir + 24) % 24; settings_set("gr_patc", spec_patc); }
    else return;
    build_player();
}
static void draw_car_page(void) {
    char b[64], v[40];
    text_c(F1, "Car", RW / 2, 4, GOLD);
    darken(0, 92, RW, RH);
    static const char *const ROWN[CARROW_N] = {"Car", "Paint", "Wheels", "Wing", "Stripe", "Pattern", "Pattern Color", "Lights"};
    for (int r = 0; r < CARROW_N; r++) {
        int y = 95 + r * 10;
        car_row_text(r, v, sizeof v);
        uint16_t col = r == c_row ? GOLD : WHITE;
        text(F0, ROWN[r], 24, y, col);
        snprintf(b, sizeof b, r == c_row ? "< %s >" : "  %s", v);
        text(F0, b, 108, y, col);
    }
    Item *it = drive_item();
    if (it) { snprintf(b, sizeof b, drive_it == -2 ? "A %s from Saved Cars" : "A %s from My Collection", VK_NAME[(it->type - IT_CAR) % V_KINDS]); text_c(F0, b, RW / 2, RH - 22, DIM); }
    if ((it ? it->pat : spec_pat) && !tx_live()) text_c(F0, "Patterns show when Art Texture is on.", RW / 2, RH - 10, DIM);
    else {
        int lk = locked_count();
        if (lk) { snprintf(b, sizeof b, "%d more in treasure chests", lk); text_c(F0, b, RW / 2, RH - 10, DIM); }
        else text_c(F0, "Everything unlocked", RW / 2, RH - 10, DIM);
    }
}

// ---------- the Rumors Heard page: newest first, where each was heard and what it said. Enter goes there with the Navigator
// The same tip heard in more than one store is one row, with every town it was heard in. rg_ix holds the newest of each, newest first.
static int rg_ix[RM_MAX], rg_n;
static bool rumor_same(const Rumor *a, const Rumor *b) {
    if (a->kind != b->kind || a->cat != b->cat || a->pct != b->pct || fabsf(a->ax - b->ax) > 1 || fabsf(a->az - b->az) > 1) return false;
    return a->kind == EV_WANT ? a->day / 3 == b->day / 3 : a->day == b->day;
}
static void rumor_groups(void) {
    rg_n = 0;
    for (int i = rm_n - 1; i >= 0; i--) {
        bool seen = false;
        for (int g = 0; g < rg_n && !seen; g++) seen = rumor_same(&rm[i], &rm[rg_ix[g]]);
        if (!seen) rg_ix[rg_n++] = i;
    }
}
static void rumor_heard(const Rumor *q, char *b, size_t n, int maxw) {   // "Heard in A", "Heard in A and B", "Heard in A, B and 2 More", fit to maxw
    const char *nm[RM_MAX]; int k = 0;
    for (int i = rm_n - 1; i >= 0; i--) {
        if (!rumor_same(&rm[i], q)) continue;
        const char *t = town_name(rm[i].hx, rm[i].hz); bool dup = false;
        for (int j = 0; j < k && !dup; j++) dup = !strcmp(nm[j], t);
        if (!dup && k < RM_MAX) { static char keep[RM_MAX][32]; snprintf(keep[k], 32, "%s", t); nm[k] = keep[k]; k++; }
    }
    for (int show = k; show >= 1; show--) {
        size_t o = (size_t)snprintf(b, n, "Heard in %s", nm[0]);
        for (int j = 1; j < show && o < n; j++) o += (size_t)snprintf(b + o, n - o, j == show - 1 && show == k ? " and %s" : ", %s", nm[j]);
        if (show < k && o < n) snprintf(b + o, n - o, " and %d More", k - show);
        if (text_w(F0, b) <= maxw) return;
    }
}
static void draw_rumors(void) {
    rumor_load();
    rumor_groups();
    darken(0, 0, RW, RH);
    inv_tabs_draw();
    char b[96];
    snprintf(b, sizeof b, rg_n == 1 ? "1 rumor." : "%d rumors.", rg_n);
    text_c(F0, b, RW / 2, 20, DIM);
    if (!rg_n) { text_c(F0, "Stores tell rumors about other towns.", RW / 2, 60, DIM); return; }
    if (rm_sel >= rg_n) rm_sel = rg_n - 1;
    int y0 = 36, vis = (RH - y0 - 20) / 26, top = rm_sel - vis / 2;
    if (top > rg_n - vis) top = rg_n - vis;
    if (top < 0) top = 0;
    for (int r = 0; r < vis && top + r < rg_n; r++) {
        int i = top + r, y = y0 + r * 26;
        const Rumor *q = &rm[rg_ix[i]];   // newest first
        bool on = i == rm_sel, today = q->day == t_day;
        if (on) gloss_rect(6, y - 2, RW - 6, y + 23, sel_bar());
        float dx = q->ax - pc.p.x, dz = q->az - pc.p.z;
        char hb[80]; int dw = 0;
        snprintf(b, sizeof b, "Day %d, ", q->day); dw = text_w(F0, b);
        rumor_heard(q, hb, sizeof hb, RW - 20 - dw - (today ? text_w(F0, "Today") + 8 : 0));
        snprintf(b, sizeof b, "Day %d, %s", q->day, hb);
        text(F0, b, 10, y, today ? GOLD : DIM);
        if (today) text(F0, "Today", RW - 10 - text_w(F0, "Today"), y, GOLD);
        char eb[64];
        TownEv e = {q->kind, q->cat, q->pct};
        ev_text(e, eb, sizeof eb);
        snprintf(b, sizeof b, "%s, %.1f %s: %s", town_name(q->ax, q->az), u_far(sqrtf(dx * dx + dz * dz) / 1000), u_fn(), eb);
        if (text_w(F0, b) > RW - 20) snprintf(b, sizeof b, "%s: %s", town_name(q->ax, q->az), eb);   // too long: the distance goes first, then the end is cut
        while (text_w(F0, b) > RW - 20 && strlen(b) > 4) b[strlen(b) - 1] = 0;
        text(F0, b, 10, y + 11, on ? WHITE : rgb565(200, 200, 210));
    }
    if (top > 0) tri_mark(RW / 2, y0 - 7, true, WHITE);
    if (top + vis < rg_n) tri_mark(RW / 2, y0 + vis * 26 - 1, false, WHITE);
    if (KEY_HINTS) text(F0, "Enter Goes There   Esc Back", 10, RH - 12, DIM);
    else text(F0, "A Goes There   B Back", 10, RH - 12, DIM);
    go_pick_draw();
}
static void rumors_key(uint16_t c) {
    rumor_load();
    rumor_groups();
    if (gp_on) { go_pick_key(c); return; }
    c = wasd(c);
    if (c == K_UP && rg_n) rm_sel = (rm_sel + rg_n - 1) % rg_n;
    else if (c == K_DOWN && rg_n) rm_sel = (rm_sel + 1) % rg_n;
    else if (c == K_ESC || c == K_M || c == K_LEFT) state = (state_t)page_back;
    else if ((c == K_ENTER || c == K_SPACE) && rg_n) {   // the Navigator takes the car to that town's store
        const Rumor *q = &rm[rg_ix[rm_sel]];
        Site s;
        if (store_nearest(q->ax, q->az, &s)) go_pick_open(&s);
    }
}

// ---------- the Navigator's second line for a store: the things you have that it pays the most for of all the stores listed,
// or else a tip about its trade. A store with more than one tip shows a different one each day.
static bool nav_hint(const Site *st, char *b, size_t n, uint16_t *col) {
    int nb = 0, first = -1;
    for (int i = 0; i < ncoll; i++) {
        const Item *it = &coll[i];
        int mine = sell_price(it, st), top = 1;
        for (int k = 0; k < nv_n && top; k++) if (nv_st[k].key != st->key && sell_price(it, &nv_st[k]) >= mine) top = 0;
        if (top) { if (first < 0) first = i; nb++; }
    }
    *col = rgb565(150, 230, 150);
    if (nb == 1) { snprintf(b, n, "Best for your %s", coll[first].name); return true; }
    if (nb > 1) { snprintf(b, n, "Best for %d of your things", nb); return true; }
    char tip[6][64]; int nt = 0;
    TownEv e = town_ev(st, t_day);
    if (e.kind == EV_SALE) snprintf(tip[nt++], 64, "%s %d%% off today", CT_ONE[e.cat], e.pct);
    else if (e.kind == EV_SHOW) snprintf(tip[nt++], 64, "Pays %d%% more for %s today", e.pct, CT_ONE[e.cat]);
    else if (e.kind == EV_SLOW) snprintf(tip[nt++], 64, "Pays %d%% less for %s today", e.pct, CT_ONE[e.cat]);
    int wc, wz, wp;
    if (wanted_at(st, t_day, &wc, &wz, &wp)) snprintf(tip[nt++], 64, "Wants %s %s, pays %d%% more", ZONE_NAME[wz], CT_ONE[wc], wp);
    Trade tr = trade_of(st, t_day);
    snprintf(tip[nt++], 64, "%s always %d%% cheaper here", CT_ONE[tr.cheap_cat], tr.cheap_pct);
    snprintf(tip[nt++], 64, "Pays %d%% extra for %s things", tr.fan_pct, ZONE_NAME[tr.fan_zone]);
    snprintf(tip[nt++], 64, tr.wk_pct > 0 ? "Pays %d%% more for %s this week" : "Pays %d%% less for %s this week", abs(tr.wk_pct), CT_ONE[tr.wk_cat]);
    int pick = (int)(hash3(st->key, (uint32_t)t_day, 0x71Bu) % (uint32_t)nt);   // a different tip on different days
    snprintf(b, n, "%s", tip[pick]);
    *col = rgb565(200, 200, 210);
    return true;
}

static void draw_bundle(void) {
    darken(0, 0, RW, RH);
    static Item *bi[NCOLL];
    int n = bundle_items(bi), have = 0, all = 0, tot = 0, now = 0;
    bool mine = bd_own || bd_sell;
    for (int i = 0; i < ncat; i++) all += bd_in(&cat_it[i]);
    for (int i = 0; i < ncoll; i++) have += bd_in(&coll[i]);
    for (int i = 0; i < n && !mine; i++) tot += group_buy(bi[i]);
    char b[64];
    const char *kn = bd_cat < 0 ? "Things" : bd_type < 0 ? CT_NAME[bd_cat] : kind_nm(bd_type);
    int cx = RW * 27 / 100;
    if (mine) snprintf(b, sizeof b, "Your %s", kn);
    else if (bd_cat < 0) snprintf(b, sizeof b, "Everything Here");
    else snprintf(b, sizeof b, bd_type < 0 ? "All %s" : "Every %s", kn);
    text_c(text_w(F1, b) < cx * 2 - 8 ? F1 : F0, b, cx, 6, GOLD);
    if (mine) {
        int paid = 0;
        for (int i = 0; i < n; i++) { paid += bi[i]->paid; now += bd_sell ? group_sell(bi[i]) : sell_at(bi[i], &st_cur, t_day); }
        tot = paid;
        snprintf(b, sizeof b, "You have %d.", n); text_c(F0, b, cx, 30, DIM);
        snprintf(b, sizeof b, "Paid $%d", paid); text_c(F0, b, cx, 50, WHITE);
        snprintf(b, sizeof b, bd_sell ? "Sell all for $%d" : cl_far ? "Nearest store pays $%d" : "This store pays $%d", now); text_c(F0, b, cx, 62, gain_col(now, paid));
        for (int i = 0; i < n && i < 9; i++) { char nm[28]; snprintf(nm, sizeof nm, "%s", bi[i]->name); int fit = (cx * 2 - 8) / F0->w; if (fit > 0 && fit < (int)sizeof nm) nm[fit] = 0; text_c(F0, nm, cx, 80 + i * 11, rgb565(190, 190, 200)); }
        if (n > 9) { snprintf(b, sizeof b, "and %d more", n - 9); text_c(F0, b, cx, 80 + 9 * 11, DIM); }
    }
    else { snprintf(b, sizeof b, "%d here, you have %d.", all, have); text_c(F0, b, cx, 30, DIM); }
    if (mine) {}
    else if (!n) text_c(F0, "You have every one of these.", cx, 50, WHITE);
    else {
        snprintf(b, sizeof b, "Buy %d for $%d", n, tot); text_c(F0, b, cx, 50, WHITE);
        if (coins < tot) { snprintf(b, sizeof b, "Needs $%d More", tot - coins); text_c(F0, b, cx, 62, rgb565(220, 110, 100)); }
        else if (ncoll + n > NCOLL) text_c(F0, "Not enough room in Collection", cx, 62, rgb565(220, 110, 100));
        for (int i = 0; i < n && i < 9; i++) { char nm[28]; snprintf(nm, sizeof nm, "%s", bi[i]->name); int fit = (cx * 2 - 8) / F0->w; if (fit > 0 && fit < (int)sizeof nm) nm[fit] = 0; text_c(F0, nm, cx, 80 + i * 11, rgb565(190, 190, 200)); }
        if (n > 9) { snprintf(b, sizeof b, "and %d more", n - 9); text_c(F0, b, cx, 80 + 9 * 11, DIM); }
    }
    // what they would all fetch in each town, the same list as on one thing
    int x0 = RW * 57 / 100, x1 = RW - 6, ty = 40, ord[ZN_N], wv[ZN_N], best = -1;
    for (int z = 0; z < ZN_N; z++) { ord[z] = z; wv[z] = -1; if (!tv_has[z] || !n) continue; wv[z] = 0; for (int i = 0; i < n; i++) wv[z] += tv_km[z] < 0.05f ? sell_at(bi[i], &st_cur, t_day) : sell_price(bi[i], &tv_site[z]); if (best < 0 || wv[z] > wv[best]) best = z; }
    for (int i = 1; i < ZN_N; i++) for (int j = i; j > 0; j--) {
        int a = ord[j - 1], c = ord[j];
        bool sw = !tv_has[a] && tv_has[c] ? true : !tv_has[c] ? false : tv_sort ? wv[c] > wv[a] : tv_km[c] < tv_km[a];
        if (!sw) break;
        ord[j - 1] = c; ord[j] = a;
    }
    text(F0, tv_sort ? "Town, Best" : "Town, Nearest", x0, ty - 14, DIM); text(F0, "Worth", x1 - text_w(F0, "Worth"), ty - 14, DIM);
    for (int r = 0; r < ZN_N; r++) {
        int z = ord[r];
        rgb_t zc = ZONE_COL[z];
        char tn[24], km[12];
        snprintf(tn, sizeof tn, "%s", tv_has[z] ? town_name(tv_site[z].x, tv_site[z].z) : ZONE_NAME[z]);
        if (!tv_has[z]) km[0] = 0; else if (tv_km[z] < 0.05f) snprintf(km, sizeof km, "Here"); else snprintf(km, sizeof km, u_far(tv_km[z]) < 9.95f ? "%.1f" : "%.0f", u_far(tv_km[z]));
        int kx = x1 - text_w(F0, "$000000") - 4 - text_w(F0, "Here"), fit = (kx - x0 - 4) / F0->w;
        if (fit > 0 && fit < (int)sizeof tn && (int)strlen(tn) > fit) tn[fit] = 0;
        text(F0, tn, x0, ty + r * 12, rgb565(CR(zc), CG(zc), CB(zc)));
        if (!tv_has[z] || !n) { text(F0, "-", x1 - text_w(F0, "-"), ty + r * 12, DIM); continue; }
        text(F0, km, kx + text_w(F0, "Here") - text_w(F0, km), ty + r * 12, DIM);
        snprintf(b, sizeof b, "$%d", wv[z]);
        text(F0, b, x1 - text_w(F0, b), ty + r * 12, z == best ? GOLD : gain_col(wv[z], tot));
    }
    if (best >= 0) {
        int g = wv[best] - tot;
        if (tv_km[best] < 0.05f) snprintf(b, sizeof b, "Best here, %s$%d", g >= 0 ? "+" : "-", g >= 0 ? g : -g);
        else snprintf(b, sizeof b, "Best %.1f %s, %s$%d", u_far(tv_km[best]), u_fn(), g >= 0 ? "+" : "-", g >= 0 ? g : -g);
        text(F0, b, x0, ty + ZN_N * 12 + 4, g >= 0 ? GOLD : rgb565(230, 120, 110));
        // all of them together, the price here over the last 7 days
        int ph[7], lo = 1 << 30, hi = 0, gy = ty + ZN_N * 12 + 30, gh = 20, bw = (x1 - x0) / 7;
        for (int d = 0; d < 7; d++) { ph[d] = 0; for (int i = 0; i < n; i++) ph[d] += mine ? sell_at(bi[i], &st_cur, t_day - 6 + d) : buy_at(bi[i], &st_cur, t_day - 6 + d); if (ph[d] < lo) lo = ph[d]; if (ph[d] > hi) hi = ph[d]; }
        text(F0, mine ? "Pays Here, Last 7 Days" : "All Here, Last 7 Days", x0, gy - 12, DIM);
        int base = lo - (hi - lo) / 3 - 1, by = gy;
        for (int d = 0; d < 7; d++) { int y = by + gh - 3 - (int)((float)(ph[d] - base) / (float)(hi - base) * (gh - 3)); fill_rect(x0 + d * bw + 1, y, x0 + d * bw + bw - 2, by + gh, d == 6 ? GOLD : rgb565(120, 130, 150)); }
        int ch = ph[0] ? (ph[6] - ph[0]) * 100 / ph[0] : 0;
        if (hi == lo || !ch) snprintf(b, sizeof b, "Steady"); else snprintf(b, sizeof b, "%s %d%%", ch > 0 ? "Up" : "Down", ch > 0 ? ch : -ch);
        text(F0, b, x0, by + gh + 2, hi == lo || !ch ? DIM : (ch < 0) != mine ? rgb565(150, 230, 150) : rgb565(230, 120, 110));
    }
    if (bd_own) { text_c(F0, KEY_HINTS ? "Esc Back   O Sort" : "B Back   Y Sort", RW / 2, RH - 12, DIM); return; }
    const char *act = bd_sell ? "Sell" : "Buy";
    int amt = bd_sell ? now : tot;
    if (bd_arm) { snprintf(b, sizeof b, KEY_HINTS ? "%s %s%d for $%d? Enter Yes, Esc No" : "%s %s%d for $%d? A Yes, B No", act, n > 1 ? "all " : "", n, amt); text_c(F0, b, RW / 2, RH - 12, GOLD); }
    else { snprintf(b, sizeof b, KEY_HINTS ? "Enter %s All   Esc Back   O Sort" : "A %s All   B Back   Y Sort", act); text_c(F0, b, RW / 2, RH - 12, DIM); }
}

// Teleport Tax: a share of what your things would fetch at that store. The share grows with how good a place it is for them,
// from 3% where they fetch little to 25% where they fetch three times their home price. Quick: one price per thing you have.
static int tele_tax(const Site *st, int *pct) {
    double worth = 0, base = 0;
    for (int i = 0; i < ncoll; i++) { worth += sell_price(&coll[i], st); base += item_value(&coll[i]); }
    float r = base > 0 ? (float)(worth / base) : 1;
    int p = (int)lroundf(4 + (r - 0.6f) * 9);
    if (p < 3) p = 3;
    if (p > 25) p = 25;
    *pct = p;
    return (int)(worth * p / 100) / 5 * 5;
}
