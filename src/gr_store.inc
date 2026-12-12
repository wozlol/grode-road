// ---------- stores: a catalog of what was made around each store, to buy, sell and collect. Included by groderoad.c.
typedef struct { uint8_t cat, type, var, zone; float ox, oz; char name[28]; } Item;   // ox oz: the store it came from
enum { CT_CARS, CT_ANIMALS, CT_BUILDINGS, CT_ASSORTED, CT_N };
static const char *const CT_NAME[CT_N] = {"Cars", "Animals", "Buildings", "Assorted"};
#define IT_CAR 200   // item types from here up are vehicle kinds
static const char *const VK_NAME[V_KINDS] = {"Sedan", "Hatchback", "Wagon", "Pickup", "Van", "Box Truck", "RV", "Bus", "Sports Car", "SUV", "Coupe", "Off Roader", "Bubble Car", "Limo", "Ice Cream Truck", "Tow Truck", "Classic"};
static const int16_t VK_VAL[V_KINDS] = {2200, 1800, 2400, 2800, 3000, 4200, 5200, 6000, 7500, 3200, 4200, 3400, 1500, 6500, 4800, 4400, 5800};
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
static void car_build(int kind, int var) {
    uint32_t keep = rng; int ks = cur_sch;
    rng = hash3((uint32_t)kind, (uint32_t)var, 7771u) | 1u; cur_sch = var % NSCH;
    Dims d;
    mset(car_parts, 40);
    build_vehicle(kind, &d);
    car_n = cmn;
    rng = keep; cur_sch = ks;
}
static float item_sizef(const Item *it) {
    if (it->type >= IT_CAR || !lib_nv[it->type]) return 1;
    float a = 0;
    for (int v = 0; v < lib_nv[it->type]; v++) a += lib[it->type][v].hgt + lib[it->type][v].rad;
    a /= lib_nv[it->type];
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
    int r = v < 100 ? 5 : v < 1000 ? 10 : 50;
    return ((int)v + r - 1) / r * r;
}
static void item_name(Item *it) {
    const char *sz = size_word(item_sizef(it));
    if (it->type >= IT_CAR) { car_build(it->type - IT_CAR, it->var); snprintf(it->name, sizeof it->name, "%s %s", color_word(car_parts[0].col), VK_NAME[(it->type - IT_CAR) % V_KINDS]); }
    else if (is_animal(it->type)) snprintf(it->name, sizeof it->name, "%s the %s%s%s", OLD_NAME[(it->var * 7 + it->type * 3) % 48], sz, sz[0] ? " " : "", TY_NAME[it->type]);
    else {
        const Model *m = &lib[it->type][it->var % (lib_nv[it->type] ? lib_nv[it->type] : 1)];
        rgb_t c = m->n ? m->p[0].col : 0;
        for (int i = 0; i < m->n; i++) if (m->p[i].role) { c = m->p[i].col; break; }
        snprintf(it->name, sizeof it->name, "%s%s%s %s", sz, sz[0] ? " " : "", color_word(c), TY_NAME[it->type]);
    }
}
// what a store pays: more for things from far off, more again from another zone
static int sell_price(const Item *it, const Site *st) {
    float km = sqrtf((it->ox - st->x) * (it->ox - st->x) + (it->oz - st->z) * (it->oz - st->z)) / 1000;
    float k = 0.6f * (1 + fminf(3, km * 0.3f)) * (it->zone != st->zone ? 1.5f : 1);
    int v = (int)(item_value(it) * k);
    return v / 5 * 5;
}

// ---------- the player's collection, kept between visits
#define NCOLL 400
static Item coll[NCOLL];
static int ncoll;
static void blob_save(const char *name, const char *txt);
static char *blob_load(const char *name);
static void coll_save(void) {
    static char buf[NCOLL * 64];
    size_t o = 0;
    for (int i = 0; i < ncoll && o < sizeof buf - 80; i++) o += (size_t)snprintf(buf + o, sizeof buf - o, "%d %d %d %d %.0f %.0f %s\n", coll[i].cat, coll[i].type, coll[i].var, coll[i].zone, coll[i].ox, coll[i].oz, coll[i].name);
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
        it.cat = (uint8_t)c; it.type = (uint8_t)t; it.var = (uint8_t)v; it.zone = (uint8_t)(z % ZN_N);
        snprintf(it.name, sizeof it.name, "%s", line + n);
        if (item_cat(it.type) < 0) continue;
        coll[ncoll++] = it;
    }
    free(s);
}

// ---------- the store page
static int cl_sel;   // the row chosen on My Collection
static Site st_cur;   // the store being visited
static Item cat_it[200];
static int ncat;
static int st_lv, st_sel[4], st_scroll, st_cat, st_sub;   // level: 0 home, 1 kinds of thing, 2 one kind, 3 the items, 4 selling
static int sub_ty[64], nsub;
static const Item *prev_it;   // the item turning in the corner
static float st_leave_x, st_leave_z;   // just left a store: not again until the car is away from it
static bool st_left;
static void store_catalog(void) {   // everything made around the store, each look of each kind once
    ncat = 0;
    uint32_t h = st_cur.key;
    for (int k = 0; k < 6 && ncat < 200; k++) {   // cars for sale, the kinds the roads here carry
        h = h * 1664525u + 1013904223u;
        Item *it = &cat_it[ncat++];
        memset(it, 0, sizeof *it);
        it->type = (uint8_t)(IT_CAR + (h >> 8) % V_KINDS); it->var = (uint8_t)((h >> 20) & 63); it->cat = CT_CARS;
        it->zone = (uint8_t)st_cur.zone; it->ox = st_cur.x; it->oz = st_cur.z;
        item_name(it);
    }
    for (int i = 0; i < CHN * CHN && ncat < 200; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n && ncat < 200; k++) {
        Obj *o = &chunks[i].o[k];
        if (item_cat(o->type) < 0) continue;
        float dx = o->x - st_cur.x, dz = o->z - st_cur.z;
        if (dx * dx + dz * dz > 420 * 420) continue;
        bool dup = false;
        for (int j = 0; j < ncat && !dup; j++) dup = cat_it[j].type == o->type && cat_it[j].var == o->var;
        if (dup) continue;
        Item *it = &cat_it[ncat++];
        memset(it, 0, sizeof *it);
        it->type = o->type; it->var = o->var; it->cat = (uint8_t)item_cat(o->type);
        it->zone = (uint8_t)st_cur.zone; it->ox = st_cur.x; it->oz = st_cur.z;
        item_name(it);
    }
}
static void store_open(const Site *st) {
    st_cur = *st;
    store_catalog();
    st_lv = 0; memset(st_sel, 0, sizeof st_sel); st_scroll = 0; prev_it = NULL;
    pc.spd = 0; pc.vel = V3(0, 0, 0); pc.cruise = false;
    state = ST_STORE;
}
static void store_close(void) { st_left = true; st_leave_x = st_cur.x; st_leave_z = st_cur.z; prev_it = NULL; state = ST_PLAY; }
static void store_check(void) {   // stopping in front of a store goes in
    if (!near_n || fly.on || pc.dead) return;
    const Site *st = &near_st[0];
    float fx = st->x + sinf(st->yaw) * 10, fz = st->z + cosf(st->yaw) * 10, dx = pc.p.x - fx, dz = pc.p.z - fz;
    if (st_left) { float lx = pc.p.x - st_leave_x, lz = pc.p.z - st_leave_z; if (lx * lx + lz * lz > 40 * 40) st_left = false; return; }
    if (dx * dx + dz * dz < 9 * 9 && fabsf(pc.spd) < 3) store_open(st);
}
static int sub_items(Item **out) {   // the items of the chosen kind
    int n = 0;
    for (int i = 0; i < ncat; i++) if (cat_it[i].cat == st_cat && cat_it[i].type == sub_ty[st_sub]) out[n++] = &cat_it[i];
    return n;
}
static int owned_count(const Item *it) { int n = 0; for (int i = 0; i < ncoll; i++) n += coll[i].type == it->type && coll[i].var == it->var; return n; }
static int st_rows(void) {
    if (st_lv == 0) return 4;
    if (st_lv == 1) return CT_N;
    if (st_lv == 2) return nsub;
    if (st_lv == 3) { Item *tmp[200]; return sub_items(tmp); }
    return ncoll;
}
static void list_move(int d, int n) {
    if (n <= 0) return;
    int *s = &st_sel[st_lv > 3 ? 3 : st_lv];
    *s = (*s + d + n) % n;
}
static void store_key(uint16_t c) {
    int n = st_rows(), *s = &st_sel[st_lv > 3 ? 3 : st_lv];
    if (*s >= n) *s = n ? n - 1 : 0;
    if (c == K_UP) list_move(-1, n);
    else if (c == K_DOWN) list_move(1, n);
    else if (c == K_ESC || c == K_M || c == K_LEFT) {
        if (st_lv == 0) store_close();
        else if (st_lv == 4) st_lv = 0;
        else st_lv--;
        st_sel[3] = st_lv == 4 ? st_sel[3] : st_sel[3];
    } else if (c == K_ENTER || c == K_RIGHT || c == K_SPACE) {
        if (st_lv == 0) {
            if (*s == 0) { st_lv = 1; st_sel[1] = 0; }
            else if (*s == 1) { st_lv = 4; st_sel[3] = 0; }
            else if (*s == 2) { page_back = ST_STORE; cl_sel = 0; state = ST_COLL; }
            else store_close();
        } else if (st_lv == 1) {
            st_cat = *s; nsub = 0;
            for (int i = 0; i < ncat && nsub < 64; i++) if (cat_it[i].cat == st_cat) { bool have = false; for (int j = 0; j < nsub; j++) have |= sub_ty[j] == cat_it[i].type; if (!have) sub_ty[nsub++] = cat_it[i].type; }
            if (nsub) { st_lv = 2; st_sel[2] = 0; }
        } else if (st_lv == 2) { if (nsub) { st_sub = *s; st_lv = 3; st_sel[3] = 0; } }
        else if (st_lv == 3) {
            Item *it[200]; int m = sub_items(it);
            if (*s < m) {
                int p = item_value(it[*s]);
                char b[48];
                if (ncoll >= NCOLL) pop("Collection Is Full");
                else if (coins < p) { snprintf(b, sizeof b, "Needs $%d More", p - coins); pop(b); }
                else { coins -= p; coll[ncoll++] = *it[*s]; coll_save(); settings_set("gr_coins", coins); snprintf(b, sizeof b, "Bought for $%d", p); pop(b); }
            }
        } else if (st_lv == 4 && *s < ncoll) {
            int p = sell_price(&coll[*s], &st_cur);
            char b[48];
            coins += p; settings_set("gr_coins", coins);
            snprintf(b, sizeof b, "Sold for $%d", p); pop(b);
            coll[*s] = coll[--ncoll]; coll_save();
            if (*s >= ncoll && ncoll) *s = ncoll - 1;
        }
    }
}
static void list_rows(int n, int sel, int x0, int x1, int y0, int vis, void (*row)(int i, int x0, int x1, int y, bool on)) {   // a scrolling list
    int top = sel - vis / 2;
    if (top > n - vis) top = n - vis;
    if (top < 0) top = 0;
    for (int r = 0; r < vis && top + r < n; r++) {
        int i = top + r, y = y0 + r * 12;
        if (i == sel) gloss_rect(x0 - 3, y - 1, x1 + 3, y + 11, sel_bar());
        row(i, x0, x1, y, i == sel);
    }
    if (top > 0) text_c(F0, "^", (x0 + x1) / 2, y0 - 10, DIM);
    if (top + vis < n) text_c(F0, "v", (x0 + x1) / 2, y0 + vis * 12, DIM);
}
static Item *rows_it[200];
static void row_cat(int i, int x0, int x1, int y, bool on) { int k = 0; for (int j = 0; j < ncat; j++) k += cat_it[j].cat == i; char b[40]; snprintf(b, sizeof b, "%s", CT_NAME[i]); text(F0, b, x0, y, on ? GOLD : k ? WHITE : DIM); snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM); }
static void row_sub(int i, int x0, int x1, int y, bool on) {
    int t = sub_ty[i], k = 0;
    for (int j = 0; j < ncat; j++) k += cat_it[j].type == t;
    char b[40];
    text(F0, t >= IT_CAR ? VK_NAME[(t - IT_CAR) % V_KINDS] : TY_NAME[t], x0, y, on ? GOLD : WHITE);
    snprintf(b, sizeof b, "%d", k); text(F0, b, x1 - text_w(F0, b), y, DIM);
}
static void row_item(int i, int x0, int x1, int y, bool on) {
    Item *it = rows_it[i];
    char b[24];
    text(F0, it->name, x0, y, on ? GOLD : WHITE);
    int own = owned_count(it);
    snprintf(b, sizeof b, own ? "x%d $%d" : "$%d", own ? own : item_value(it), item_value(it));
    if (!own) snprintf(b, sizeof b, "$%d", item_value(it));
    text(F0, b, x1 - text_w(F0, b), y, coins >= item_value(it) ? rgb565(150, 230, 150) : rgb565(220, 110, 100));
}
static void row_sell(int i, int x0, int x1, int y, bool on) {
    char b[24];
    rgb_t zc = ZONE_COL[coll[i].zone];
    text(F0, coll[i].name, x0, y, on ? GOLD : WHITE);
    snprintf(b, sizeof b, "$%d", sell_price(&coll[i], &st_cur));
    text(F0, b, x1 - text_w(F0, b), y, rgb565(CR(zc), CG(zc), CB(zc)));
}
static void draw_store(void) {
    int pw = RW * 62 / 100;   // the list on the left, the turning item on the right
    darken(0, 0, pw, RH);
    char b[48];
    rgb_t zc = ZONE_COL[st_cur.zone];
    uint16_t zcol = rgb565(CR(zc), CG(zc), CB(zc));
    snprintf(b, sizeof b, "%s Store", ZONE_NAME[st_cur.zone]);
    text_c(F1, b, pw / 2, 4, zcol);
    snprintf(b, sizeof b, "$%d", coins);
    text(F0, b, RW - 4 - text_w(F0, b), 3, rgb565(150, 230, 150));
    int x0 = 10, x1 = pw - 8, y0 = 34, vis = (RH - y0 - 30) / 12;
    prev_it = NULL;
    if (st_lv == 0) {
        static const char *const H[4] = {"Buy", "Sell", "My Collection", "Leave"};
        for (int r = 0; r < 4; r++) { int y = y0 + r * 14; if (r == st_sel[0]) gloss_rect(x0 - 3, y - 1, x1 + 3, y + 11, sel_bar()); text(F0, H[r], x0, y, r == st_sel[0] ? GOLD : WHITE); }
        snprintf(b, sizeof b, "%d things made near here.", ncat);
        text(F0, b, x0, y0 + 64, DIM);
        text(F0, "Things from far away sell for more.", x0, y0 + 78, DIM);
    } else if (st_lv == 1) { text(F0, "Buy", x0, 20, DIM); list_rows(CT_N, st_sel[1], x0, x1, y0, vis, row_cat); }
    else if (st_lv == 2) { text(F0, CT_NAME[st_cat], x0, 20, DIM); list_rows(nsub, st_sel[2], x0, x1, y0, vis, row_sub); }
    else if (st_lv == 3) {
        int n = sub_items(rows_it);
        int t = sub_ty[st_sub];
        snprintf(b, sizeof b, "%s, %s", CT_NAME[st_cat], t >= IT_CAR ? VK_NAME[(t - IT_CAR) % V_KINDS] : TY_NAME[t]);
        text(F0, b, x0, 20, DIM);
        if (st_sel[3] >= n) st_sel[3] = n ? n - 1 : 0;
        list_rows(n, st_sel[3], x0, x1, y0, vis, row_item);
        if (n) prev_it = rows_it[st_sel[3]];
    } else {
        text(F0, "Sell", x0, 20, DIM);
        if (!ncoll) text(F0, "Nothing to sell yet.", x0, y0, DIM);
        else { if (st_sel[3] >= ncoll) st_sel[3] = ncoll - 1; list_rows(ncoll, st_sel[3], x0, x1, y0, vis, row_sell); prev_it = &coll[st_sel[3]]; }
        text(F0, "The store does not take prizes.", x0, RH - 24, DIM);
    }
    if (prev_it) { text_c(F0, prev_it->name, pw + (RW - pw) / 2, RH - 36, WHITE); snprintf(b, sizeof b, "From the %s", ZONE_NAME[prev_it->zone]); rgb_t c2 = ZONE_COL[prev_it->zone]; text_c(F0, b, pw + (RW - pw) / 2, RH - 24, rgb565(CR(c2), CG(c2), CB(c2))); }
    text(F0, "Enter Picks   Esc Back", x0, RH - 12, DIM);
}

// ---------- My Collection: everything bought, where it came from and what it is worth at home
static void row_coll(int i, int x0, int x1, int y, bool on) {
    char b[24];
    rgb_t zc = ZONE_COL[coll[i].zone];
    text(F0, coll[i].name, x0, y, on ? GOLD : WHITE);
    snprintf(b, sizeof b, "%s", ZONE_NAME[coll[i].zone]);
    text(F0, b, x1 - text_w(F0, b), y, rgb565(CR(zc), CG(zc), CB(zc)));
}
static void draw_coll(void) {
    int pw = RW * 62 / 100;
    darken(0, 0, pw, RH);
    char b[48];
    int worth = 0;
    for (int i = 0; i < ncoll; i++) worth += item_value(&coll[i]);
    text_c(F1, "My Collection", pw / 2, 4, GOLD);
    snprintf(b, sizeof b, "%d things, worth $%d at home", ncoll, worth);
    text(F0, b, 10, 20, DIM);
    prev_it = NULL;
    if (!ncoll) text(F0, "Buy things at any store.", 10, 34, DIM);
    else { if (cl_sel >= ncoll) cl_sel = ncoll - 1; list_rows(ncoll, cl_sel, 10, pw - 8, 34, (RH - 34 - 30) / 12, row_coll); prev_it = &coll[cl_sel]; }
    if (prev_it) text_c(F0, prev_it->name, pw + (RW - pw) / 2, RH - 36, WHITE);
    text(F0, ncoll ? "Enter Renames   Esc Back" : "Esc Back", 10, RH - 12, DIM);
}
static char rn_buf[28];
static int rn_cur;
static void rename_open(void) {
    if (!ncoll) return;
    snprintf(rn_buf, sizeof rn_buf, "%s", coll[cl_sel].name);
    rn_cur = (int)strlen(rn_buf);
    SDL_StartTextInput();
    state = ST_RENAME;
}
static void rename_done(bool keep) {
    SDL_StopTextInput();
    while (rn_cur > 0 && strlen(rn_buf) && rn_buf[strlen(rn_buf) - 1] == ' ') rn_buf[strlen(rn_buf) - 1] = 0;   // no trailing spaces
    if (keep && rn_buf[0]) { snprintf(coll[cl_sel].name, sizeof coll[cl_sel].name, "%s", rn_buf); coll_save(); }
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
    text_c(F1, "Rename", RW / 2, 4, GOLD);
    int w = text_w(F0, rn_buf), x = RW / 2 - w / 2, y = RH / 2 - 10;
    gloss_rect(x - 8, y - 4, x + w + 12, y + 13, sel_bar());
    text(F0, rn_buf, x, y, WHITE);
    char pre[28];
    snprintf(pre, sizeof pre, "%.*s", rn_cur, rn_buf);
    int cx = x + text_w(F0, pre);
    if (((int)(game_t * 3)) & 1 || true) fill_rect(cx, y + 10, cx + 6, y + 11, GOLD);
    text_c(F0, "Type, or Up and Down change the letter.", RW / 2, y + 26, DIM);
    text_c(F0, "Left and Right move.", RW / 2, y + 38, DIM);
    text(F0, "Enter Keeps   Esc Cancels", 10, RH - 12, DIM);
}
static void coll_key(uint16_t c) {
    if (c == K_ENTER) { rename_open(); return; }
    if (c == K_UP && ncoll) cl_sel = (cl_sel + ncoll - 1) % ncoll;
    else if (c == K_DOWN && ncoll) cl_sel = (cl_sel + 1) % ncoll;
    else if (c == K_ESC || c == K_M || c == K_LEFT) state = (state_t)page_back;
}
// the chosen item, turning in the clear part of the screen
static void draw_pview(void) {
    v3 r = V3(camR[0], camR[1], camR[2]), u = V3(camR[3], camR[4], camR[5]), f = V3(camR[6], camR[7], camR[8]);
    for (int i = 0; i < 16 && pview_first + i < (int)lib_nv[P_PRIZE]; i++) {
        const Model *m = &lib[P_PRIZE][pview_first + i];
        float sc = 1.1f / fmaxf(0.3f, fmaxf(m->rad, m->hgt * 0.55f));
        v3 pos = vadd(cam_p, vadd(vmul(f, 14), vadd(vmul(r, ((i % 4) - 1.5f) * 3.6f), vmul(u, (1.5f - i / 4) * 2.6f + 0.2f - m->hgt * sc * 0.5f))));
        float W[9];
        rot_ypr(0.6f, 0.25f, 0, W);
        draw_model(m->p, m->n, W, pos, sc, 9, 0, false, m->n);
    }
}
static void draw_preview(void) {
    if (pview_first >= 0) { draw_pview(); return; }
    if (!prev_it || (state != ST_STORE && state != ST_COLL)) return;
    const MPart *p; int n; float rad, hgt;
    if (prev_it->type >= IT_CAR) { car_build(prev_it->type - IT_CAR, prev_it->var); p = car_parts; n = car_n; rad = 3; hgt = 2; }
    else { const Model *m = &lib[prev_it->type][prev_it->var % (lib_nv[prev_it->type] ? lib_nv[prev_it->type] : 1)]; p = m->p; n = m->n; rad = m->rad; hgt = m->hgt; }
    v3 r = V3(camR[0], camR[1], camR[2]), u = V3(camR[3], camR[4], camR[5]), f = V3(camR[6], camR[7], camR[8]);
    float sc = 2.0f / fmaxf(0.3f, fmaxf(rad, hgt * 0.62f));
    v3 pos = vadd(cam_p, vadd(vmul(f, 10), vadd(vmul(r, 3.9f), vmul(u, -0.4f - hgt * sc * 0.5f))));
    float W[9];
    rot_ypr(game_t * 0.8f, 0, 0, W);
    draw_model(p, n, W, pos, sc, 9, 0, false, n);
}
