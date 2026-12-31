// Grode Road: farm life and prizes. Livestock and wild animals, farm buildings with more variety, field fences,
// farmsteads with pens, and prizes to find on parking garages and flat roofs. Included by gr_world.inc after chunk_add.


// ---------- animals: each kind built in many coats and poses, then sized one by one when placed
static void build_animals(void) {
    for (int v = 0; v < NVAR; v++) {   // cows
        lib_begin();
        static const rgb_t CC[6] = {C3(240, 238, 232), C3(30, 28, 28), C3(140, 62, 36), C3(196, 150, 96), C3(176, 102, 50), C3(120, 104, 90)};
        int k = v % 6;
        rgb_t b = cmix(CC[k], C3(128, 110, 96), frange(0, 0.12f)), dk = C3(34, 30, 30);
        P(M_BOX, 0.95f, 1.0f, 2.1f, 0, 1.15f, 0, b);
        for (int i = 0; i < 4; i++) P(M_BOX, 0.2f, 0.75f, 0.2f, i & 1 ? 0.32f : -0.32f, 0.38f, i & 2 ? 0.75f : -0.75f, k == 0 ? C3(220, 216, 210) : cscale(b, 0.8f));
        bool graze = v % 3 == 0;
        float hy = graze ? 0.6f : 1.45f, hz = graze ? 1.3f : 1.3f;
        rgb_t face = k == 2 ? C3(236, 232, 224) : b;
        PR(M_BOX, 0.42f, 0.45f, 0.62f, 0, hy, hz, 0, graze ? -0.7f : 0, 0, face);
        PD(M_BOX, 0.38f, 0.22f, 0.14f, 0, hy - (graze ? 0.25f : 0.1f), hz + (graze ? 0.25f : 0.33f), k == 1 ? C3(60, 50, 50) : C3(214, 150, 150));
        PD(M_BOX, 0.8f, 0.1f, 0.12f, 0, hy + 0.2f, hz - 0.15f, b);   // ears
        if (frand() < 0.35f) PD(M_BOX, 0.75f, 0.07f, 0.07f, 0, hy + 0.3f, hz - 0.1f, C3(230, 220, 190));   // horns
        if (frand() < 0.5f) PD(M_BOX, 0.32f, 0.18f, 0.36f, 0, 0.58f, -0.45f, C3(226, 160, 160));
        PD(M_BOX, 0.06f, 0.7f, 0.06f, 0, 1.0f, -1.07f, b);
        if (k == 0) for (int i = 0; i < 3; i++) PD(M_BOX, 0.97f, frange(0.35f, 0.7f), frange(0.4f, 0.8f), 0, frange(1.0f, 1.4f), frange(-0.7f, 0.7f), C3(28, 26, 26));   // black patches
        if (k == 4) P(M_BOX, 1.05f, 0.4f, 2.15f, 0, 1.0f, 0, cscale(b, 1.1f));   // shaggy coat
        lib_end(P_COW);
    }
    for (int v = 0; v < NVAR; v++) {   // sheep
        lib_begin();
        static const rgb_t WC[5] = {C3(240, 236, 224), C3(226, 214, 190), C3(170, 166, 160), C3(120, 92, 70), C3(44, 40, 40)};
        rgb_t w = WC[v % 7 < 5 ? v % 7 % 3 : 3 + (v & 1)], face = v % 4 == 0 ? C3(30, 28, 28) : v % 4 == 1 ? C3(236, 230, 220) : C3(110, 86, 70);
        P(M_ICO, 0.95f, 0.85f, 1.35f, 0, 0.85f, 0, w);
        for (int i = 0; i < 4; i++) P(M_BOX, 0.1f, 0.5f, 0.1f, i & 1 ? 0.25f : -0.25f, 0.25f, i & 2 ? 0.4f : -0.4f, C3(40, 36, 36));
        bool graze = v % 3 != 2;
        PR(M_BOX, 0.3f, 0.35f, 0.42f, 0, graze ? 0.45f : 1.0f, 0.78f, 0, graze ? -0.8f : 0, 0, face);
        PD(M_BOX, 0.55f, 0.08f, 0.12f, 0, graze ? 0.55f : 1.1f, 0.7f, face);
        lib_end(P_SHEEP);
    }
    for (int v = 0; v < NVAR; v++) {   // horses
        lib_begin();
        static const rgb_t HC[6] = {C3(120, 64, 36), C3(166, 84, 40), C3(34, 30, 30), C3(220, 216, 210), C3(206, 168, 96), C3(150, 146, 140)};
        int k = v % 6;
        rgb_t c = HC[k], mane = k == 0 || k == 1 ? C3(30, 24, 22) : k == 4 ? C3(240, 230, 200) : cscale(c, 0.7f), leg = k == 0 ? C3(30, 24, 22) : c;
        P(M_BOX, 0.62f, 0.72f, 1.75f, 0, 1.35f, 0, c);
        for (int i = 0; i < 4; i++) {
            float x = i & 1 ? 0.2f : -0.2f, z = i & 2 ? 0.65f : -0.65f;
            P(M_BOX, 0.14f, 1.0f, 0.14f, x, 0.5f, z, leg);
            if (frand() < 0.3f) PD(M_BOX, 0.16f, 0.3f, 0.16f, x, 0.15f, z, C3(236, 232, 226));
        }
        bool graze = v % 3 == 0;
        if (graze) { PR(M_BOX, 0.3f, 0.95f, 0.4f, 0, 1.05f, 1.0f, 0, -2.2f, 0, c); PR(M_BOX, 0.26f, 0.28f, 0.62f, 0, 0.45f, 1.3f, 0, -1.3f, 0, c); }
        else {
            PR(M_BOX, 0.3f, 0.9f, 0.4f, 0, 1.85f, 0.85f, 0, -0.55f, 0, c);
            PR(M_BOX, 0.26f, 0.28f, 0.62f, 0, 2.25f, 1.2f, 0, -0.4f, 0, c);
            PR(M_BOX, 0.08f, 0.85f, 0.3f, 0, 1.95f, 0.78f, 0, -0.55f, 0, mane);
        }
        if (frand() < 0.3f) PD(M_BOX, 0.1f, 0.3f, 0.3f, 0, graze ? 0.6f : 2.3f, graze ? 1.45f : 1.35f, C3(236, 232, 226));   // a blaze
        if (k == 3 && frand() < 0.5f) for (int i = 0; i < 3; i++) PD(M_BOX, 0.64f, frange(0.3f, 0.5f), frange(0.4f, 0.6f), 0, frange(1.2f, 1.5f), frange(-0.6f, 0.6f), C3(120, 70, 40));
        PR(M_BOX, 0.12f, 0.8f, 0.12f, 0, 1.1f, -0.95f, 0, 0.3f, 0, mane);
        lib_end(P_HORSE);
    }
    for (int v = 0; v < NVAR; v++) {   // goats
        lib_begin();
        static const rgb_t GC[5] = {C3(236, 232, 224), C3(130, 86, 52), C3(40, 36, 34), C3(190, 160, 120), C3(150, 146, 140)};
        rgb_t c = GC[v % 5];
        P(M_BOX, 0.45f, 0.6f, 0.95f, 0, 0.75f, 0, c);
        if (v & 1) PD(M_BOX, 0.47f, 0.3f, 0.5f, 0, 0.85f, -0.2f, GC[(v + 2) % 5]);
        for (int i = 0; i < 4; i++) P(M_BOX, 0.1f, 0.45f, 0.1f, i & 1 ? 0.15f : -0.15f, 0.22f, i & 2 ? 0.35f : -0.35f, cscale(c, 0.85f));
        bool graze = v % 3 == 0;
        float hy = graze ? 0.5f : 1.15f;
        PR(M_BOX, 0.24f, 0.28f, 0.38f, 0, hy, 0.6f, 0, graze ? -0.8f : -0.2f, 0, c);
        PD(M_BOX, 0.08f, 0.18f, 0.08f, 0, hy - 0.22f, 0.72f, cscale(c, 0.6f));   // beard
        if (v % 4 != 3) for (int s = -1; s <= 1; s += 2) PR(M_BOX, 0.05f, 0.3f, 0.05f, s * 0.07f, hy + 0.22f, 0.5f, 0, 0.6f, s * 0.15f, C3(170, 150, 120));
        PD(M_BOX, 0.06f, 0.2f, 0.06f, 0, 0.95f, -0.5f, c);
        lib_end(P_GOAT);
    }
    for (int v = 0; v < NVAR; v++) {   // pigs
        lib_begin();
        int k = v % 4;
        rgb_t c = k == 0 ? C3(240, 176, 170) : k == 1 ? C3(236, 186, 176) : k == 2 ? C3(40, 34, 34) : C3(196, 110, 60);
        P(M_BOX, 0.62f, 0.6f, 1.15f, 0, 0.55f, 0, c);
        if (k == 1) for (int i = 0; i < 3; i++) PD(M_BOX, 0.64f, frange(0.2f, 0.35f), frange(0.2f, 0.4f), 0, frange(0.5f, 0.75f), frange(-0.4f, 0.4f), C3(40, 34, 34));
        if (k == 2) PD(M_BOX, 0.64f, 0.62f, 0.3f, 0, 0.56f, 0.2f, C3(236, 232, 226));
        for (int i = 0; i < 4; i++) P(M_BOX, 0.13f, 0.28f, 0.13f, i & 1 ? 0.2f : -0.2f, 0.14f, i & 2 ? 0.38f : -0.38f, cscale(c, 0.85f));
        P(M_BOX, 0.45f, 0.42f, 0.3f, 0, 0.6f, 0.7f, c);
        PD(M_BOX, 0.22f, 0.18f, 0.1f, 0, 0.55f, 0.88f, cscale(c, k == 2 ? 1.6f : 0.85f));
        PD(M_BOX, 0.5f, 0.12f, 0.12f, 0, 0.84f, 0.62f, c);
        lib_end(P_PIG);
    }
    for (int v = 0; v < NVAR; v++) {   // deer, and in the first few a moose
        lib_begin();
        bool moose = v < 4, buck = moose ? v < 3 : (v & 1);
        rgb_t c = moose ? C3(70, 52, 40) : cmix(C3(150, 104, 62), C3(120, 86, 54), frand()), belly = C3(226, 214, 196);
        float k = moose ? 1.5f : 1;
        P(M_BOX, 0.42f * k, 0.55f * k, 1.25f * k, 0, 1.0f * k, 0, c);
        if (!moose) PD(M_BOX, 0.36f, 0.12f, 1.0f, 0, 0.74f, 0, belly);
        for (int i = 0; i < 4; i++) P(M_BOX, 0.08f * k, 0.75f * k, 0.08f * k, (i & 1 ? 0.14f : -0.14f) * k, 0.37f * k, (i & 2 ? 0.48f : -0.48f) * k, cscale(c, 0.85f));
        bool graze = v % 4 == 1;
        float hy = (graze ? 0.55f : 1.75f) * k, hz = (graze ? 0.85f : 0.8f) * k;
        PR(M_BOX, 0.18f * k, 0.6f * k, 0.22f * k, 0, (graze ? 0.85f : 1.42f) * k, (graze ? 0.75f : 0.62f) * k, 0, graze ? -2.0f : -0.35f, 0, c);
        PR(M_BOX, 0.18f * k, 0.2f * k, 0.42f * k, 0, hy, hz, 0, graze ? -1.2f : 0, 0, c);
        PD(M_BOX, 0.4f * k, 0.08f, 0.1f, 0, hy + 0.12f * k, hz - 0.12f * k, c);
        if (!moose) PD(M_BOX, 0.12f, 0.14f, 0.06f, 0, 1.12f, -0.64f, belly);
        if (buck) {
            rgb_t an = C3(214, 196, 160);
            for (int s = -1; s <= 1; s += 2) {
                if (moose) PR(M_BOX, 0.6f, 0.05f, 0.35f, s * 0.42f, hy + 0.32f, hz - 0.15f, 0, 0, s * 0.35f, an);
                else {
                    PR(M_BOX, 0.04f, 0.5f, 0.04f, s * 0.12f, hy + 0.32f, hz - 0.1f, 0, 0.2f, s * 0.5f, an);
                    PR(M_BOX, 0.03f, 0.25f, 0.03f, s * 0.2f, hy + 0.5f, hz, 0, -0.4f, s * 0.2f, an);
                }
            }
        }
        lib_end(P_DEER);
    }
    for (int v = 0; v < NVAR; v++) {   // rabbits
        lib_begin();
        rgb_t c = v % 3 == 0 ? C3(150, 130, 110) : v % 3 == 1 ? C3(120, 112, 104) : C3(176, 150, 120);
        P(M_ICO, 0.3f, 0.3f, 0.45f, 0, 0.18f, 0, c);
        P(M_ICO, 0.2f, 0.2f, 0.22f, 0, 0.34f, 0.2f, c);
        for (int s = -1; s <= 1; s += 2) PR(M_BOX, 0.05f, 0.22f, 0.04f, s * 0.05f, 0.52f, 0.16f, 0, 0.3f, s * 0.15f, c);
        PD(M_ICO, 0.1f, 0.1f, 0.1f, 0, 0.22f, -0.24f, C3(240, 236, 230));
        lib_end(P_RABBIT);
    }
}


// ---------- more animals: pets, desert, mountain, woods and savanna kinds, each in many coats and builds
static void build_animals2(void) {
    for (int v = 0; v < NVAR; v++) {   // dogs: small, medium and big builds, floppy or pointed ears
        lib_begin();
        static const rgb_t DC[8] = {C3(214, 168, 90), C3(36, 32, 30), C3(236, 230, 220), C3(130, 80, 44), C3(150, 146, 140), C3(196, 120, 60), C3(90, 60, 40), C3(226, 206, 170)};
        int k = v % 8, b = (v / 8) % 4;
        rgb_t c = DC[k], c2 = k == 2 ? C3(60, 50, 44) : k == 1 ? C3(170, 120, 70) : C3(240, 236, 228);
        float L = b == 0 ? 0.55f : b == 1 ? 0.8f : b == 2 ? 1.0f : 0.7f, H = b == 0 ? 0.22f : b == 3 ? 0.3f : 0.45f, T = b == 3 ? 0.36f : L * 0.42f;
        P(M_BOX, L * 0.42f, T, L, 0, H + T * 0.5f, 0, c);
        if (v & 1) PD(M_BOX, L * 0.43f, T * 0.5f, L * 0.4f, 0, H + T * 0.4f, L * 0.2f, c2);   // a chest patch
        for (int i = 0; i < 4; i++) P(M_BOX, L * 0.12f, H, L * 0.12f, i & 1 ? L * 0.14f : -L * 0.14f, H * 0.5f, i & 2 ? L * 0.38f : -L * 0.38f, c);
        bool sit = v % 5 == 0;
        float hy = H + T + L * 0.18f, hz = L * 0.55f;
        P(M_BOX, L * 0.32f, L * 0.3f, L * 0.32f, 0, hy, hz, c);
        PD(M_BOX, L * 0.18f, L * 0.15f, L * 0.22f, 0, hy - L * 0.06f, hz + L * 0.24f, cscale(c, 0.85f));   // snout
        PD(M_BOX, L * 0.07f, L * 0.06f, L * 0.05f, 0, hy - L * 0.02f, hz + L * 0.36f, C3(30, 26, 26));   // nose
        for (int sd = -1; sd <= 1; sd += 2) {
            if (v % 3 == 0) PR(M_BOX, L * 0.06f, L * 0.18f, L * 0.08f, sd * L * 0.12f, hy + L * 0.2f, hz - L * 0.04f, 0, 0, sd * 0.2f, cscale(c, 0.9f));   // pointed
            else PR(M_BOX, L * 0.05f, L * 0.2f, L * 0.12f, sd * L * 0.18f, hy - L * 0.02f, hz, 0, 0, sd * 0.25f, cscale(c, 0.75f));   // floppy
        }
        PR(M_BOX, L * 0.07f, L * 0.07f, L * 0.4f, 0, H + T + (sit ? 0 : L * 0.1f), -L * 0.62f, 0, sit ? 0.2f : -0.7f, 0, c);   // tail up, or down when sitting
        if (v % 7 == 3) PD(M_BOX, L * 0.34f, L * 0.06f, L * 0.06f, 0, hy - L * 0.18f, hz - L * 0.1f, C3(200, 40, 40));   // a red collar
        lib_end(P_DOG);
    }
    for (int v = 0; v < NVAR; v++) {   // cats: big ones, tabby, black, gray, white, calico and tuxedo, some sitting
        lib_begin();
        static const rgb_t CC[6] = {C3(226, 140, 60), C3(30, 28, 30), C3(140, 140, 146), C3(240, 236, 230), C3(236, 226, 210), C3(30, 28, 30)};
        int k = v % 6;
        rgb_t c = CC[k];
        bool sit = v % 4 == 1;
        if (sit) {
            PR(M_BOX, 0.36f, 0.6f, 0.45f, 0, 0.36f, 0, 0, 0.35f, 0, c);
            P(M_BOX, 0.3f, 0.26f, 0.26f, 0, 0.75f, 0.12f, c);
            PD(M_BOX, 0.08f, 0.06f, 0.75f, 0.18f, 0.04f, 0, c);   // tail round the feet
        } else {
            P(M_BOX, 0.3f, 0.3f, 0.85f, 0, 0.5f, 0, c);
            for (int i = 0; i < 4; i++) P(M_BOX, 0.08f, 0.36f, 0.08f, i & 1 ? 0.1f : -0.1f, 0.18f, i & 2 ? 0.32f : -0.32f, c);
            P(M_BOX, 0.3f, 0.26f, 0.26f, 0, 0.72f, 0.5f, c);
            PR(M_BOX, 0.06f, 0.06f, 0.7f, 0, 0.82f, -0.62f, 0, -1.0f, 0, c);   // tail up
        }
        float hy = sit ? 0.75f : 0.72f, hz = sit ? 0.12f : 0.5f;
        for (int sd = -1; sd <= 1; sd += 2) PR(M_PYR, 0.1f, 0.13f, 0.06f, sd * 0.1f, hy + 0.18f, hz - 0.02f, 0, 0, 0, c);   // ears
        if (k == 0 || k == 2) for (int i = 0; i < 4; i++) PD(M_BOX, 0.31f, 0.31f, 0.05f, 0, sit ? 0.4f : 0.5f, -0.3f + i * 0.17f, cscale(c, 0.7f));   // tabby stripes
        if (k == 4) { PD(M_BOX, 0.31f, 0.2f, 0.3f, 0, sit ? 0.45f : 0.6f, -0.2f, C3(226, 140, 60)); PD(M_BOX, 0.31f, 0.18f, 0.25f, 0, sit ? 0.3f : 0.55f, 0.15f, C3(40, 36, 36)); }   // calico
        if (k == 5) PD(M_BOX, 0.31f, 0.2f, 0.2f, 0, hy - 0.18f, hz + 0.04f, C3(240, 238, 234));   // tuxedo bib
        PD(M_BOX, 0.12f, 0.05f, 0.03f, 0, hy + 0.04f, hz + 0.14f, k == 1 || k == 5 ? C3(230, 210, 60) : C3(90, 170, 90));   // eyes
        lib_end(P_CAT);
    }
    for (int v = 0; v < NVAR; v++) {   // big lizards: long and low, sprawled legs, a long tail
        lib_begin();
        static const rgb_t LC[5] = {C3(96, 120, 60), C3(120, 100, 70), C3(110, 110, 104), C3(190, 166, 110), C3(70, 96, 70)};
        rgb_t c = LC[v % 5], sp = cmix(c, C3(230, 214, 150), 0.5f);
        P(M_BOX, 0.4f, 0.24f, 0.9f, 0, 0.26f, 0, c);
        P(M_BOX, 0.22f, 0.16f, 0.38f, 0, 0.28f, 0.6f, c);
        PD(M_BOX, 0.18f, 0.12f, 0.2f, 0, 0.26f, 0.85f, cscale(c, 0.9f));
        for (int i = 0; i < 3; i++) P(M_BOX, 0.26f - i * 0.07f, 0.16f - i * 0.03f, 0.45f, 0, 0.22f - i * 0.03f, -0.65f - i * 0.42f, c);
        for (int i = 0; i < 4; i++) {
            float sx = i & 1 ? 1 : -1, z = i & 2 ? 0.3f : -0.3f;
            PR(M_BOX, 0.3f, 0.08f, 0.09f, sx * 0.32f, 0.16f, z, 0, 0, sx * -0.5f, cscale(c, 0.9f));
            P(M_BOX, 0.08f, 0.14f, 0.12f, sx * 0.45f, 0.06f, z + 0.03f, cscale(c, 0.85f));
        }
        if (v & 1) for (int i = 0; i < 5; i++) PD(M_BOX, 0.08f, 0.02f, 0.08f, (i & 1 ? 0.1f : -0.08f), 0.385f, -0.35f + i * 0.16f, sp);
        if (v % 4 == 2) PD(M_BOX, 0.04f, 0.08f, 0.8f, 0, 0.42f, 0, cscale(c, 0.7f));   // a ridge down the back
        lib_end(P_LIZARD);
    }
    for (int v = 0; v < NVAR; v++) {   // ostriches
        lib_begin();
        bool male = v & 1;
        rgb_t body = male ? C3(30, 28, 28) : C3(130, 112, 92), skin = male ? C3(214, 150, 140) : C3(176, 160, 150);
        P(M_ICO, 0.8f, 0.7f, 1.05f, 0, 1.35f, 0, body);
        PD(M_ICO, 0.5f, 0.35f, 0.3f, 0, 1.5f, -0.5f, male ? C3(244, 240, 232) : C3(200, 190, 176));   // the tail plume
        for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.1f, 1.05f, 0.1f, s * 0.16f, 0.52f, 0.05f, skin);
        bool low = v % 4 == 2;
        PR(M_BOX, 0.08f, 0.9f, 0.08f, 0, low ? 1.25f : 1.95f, low ? 0.75f : 0.4f, 0, low ? -1.8f : -0.15f, 0, skin);
        float hy = low ? 1.0f : 2.4f, hz = low ? 1.15f : 0.47f;
        P(M_BOX, 0.12f, 0.12f, 0.2f, 0, hy, hz, skin);
        PD(M_BOX, 0.06f, 0.04f, 0.1f, 0, hy - 0.03f, hz + 0.14f, C3(200, 170, 120));
        lib_end(P_OSTRICH);
    }
    for (int v = 0; v < NVAR; v++) {   // camels, with one hump or two
        lib_begin();
        rgb_t c = cmix(C3(196, 156, 100), C3(150, 110, 70), frand());
        P(M_BOX, 0.7f, 0.75f, 1.7f, 0, 1.5f, 0, c);
        if (v & 1) P(M_ICO, 0.6f, 0.6f, 0.75f, 0, 1.95f, 0, c);
        else { P(M_ICO, 0.55f, 0.5f, 0.55f, 0, 1.92f, 0.38f, c); P(M_ICO, 0.55f, 0.5f, 0.55f, 0, 1.92f, -0.38f, c); }
        for (int i = 0; i < 4; i++) P(M_BOX, 0.14f, 1.2f, 0.14f, i & 1 ? 0.22f : -0.22f, 0.6f, i & 2 ? 0.62f : -0.62f, cscale(c, 0.92f));
        PR(M_BOX, 0.22f, 0.9f, 0.26f, 0, 1.75f, 1.0f, 0, 0.7f, 0, c);
        PR(M_BOX, 0.2f, 0.6f, 0.24f, 0, 2.25f, 1.32f, 0, -0.2f, 0, c);
        PR(M_BOX, 0.22f, 0.22f, 0.5f, 0, 2.5f, 1.5f, 0, 0.1f, 0, c);
        PD(M_BOX, 0.06f, 0.5f, 0.06f, 0, 1.3f, -0.88f, cscale(c, 0.7f));
        lib_end(P_CAMEL);
    }
    for (int v = 0; v < NVAR; v++) {   // llamas, woolly with banana ears
        lib_begin();
        static const rgb_t LL[5] = {C3(240, 236, 226), C3(150, 100, 60), C3(40, 34, 32), C3(220, 196, 150), C3(120, 110, 104)};
        rgb_t c = LL[v % 5];
        P(M_BOX, 0.55f, 0.6f, 1.1f, 0, 1.05f, 0, c);
        for (int i = 0; i < 4; i++) P(M_BOX, 0.12f, 0.8f, 0.12f, i & 1 ? 0.17f : -0.17f, 0.4f, i & 2 ? 0.38f : -0.38f, cscale(c, 0.9f));
        P(M_BOX, 0.22f, 0.8f, 0.24f, 0, 1.55f, 0.48f, c);
        P(M_BOX, 0.2f, 0.2f, 0.36f, 0, 1.98f, 0.6f, c);
        for (int sd = -1; sd <= 1; sd += 2) PR(M_BOX, 0.05f, 0.2f, 0.06f, sd * 0.07f, 2.15f, 0.5f, 0, 0, sd * 0.2f, c);
        if (v % 3 == 1) PD(M_BOX, 0.57f, 0.15f, 0.5f, 0, 1.38f, 0, LL[(v + 2) % 5]);   // a woven blanket
        PD(M_BOX, 0.1f, 0.2f, 0.1f, 0, 1.2f, -0.6f, c);
        lib_end(P_LLAMA);
    }
    for (int v = 0; v < NVAR; v++) {   // bears: brown, black and cinnamon
        lib_begin();
        static const rgb_t BC[3] = {C3(100, 66, 40), C3(34, 30, 30), C3(150, 96, 56)};
        rgb_t c = cmix(BC[v % 3], C3(80, 60, 40), frange(0, 0.15f));
        P(M_BOX, 0.85f, 0.8f, 1.5f, 0, 0.85f, 0, c);
        P(M_ICO, 0.9f, 0.5f, 0.6f, 0, 1.2f, 0.4f, c);   // the shoulder hump
        for (int i = 0; i < 4; i++) P(M_BOX, 0.24f, 0.5f, 0.26f, i & 1 ? 0.27f : -0.27f, 0.25f, i & 2 ? 0.52f : -0.52f, cscale(c, 0.9f));
        P(M_BOX, 0.46f, 0.42f, 0.42f, 0, 1.0f, 0.88f, c);
        PD(M_BOX, 0.22f, 0.18f, 0.2f, 0, 0.92f, 1.16f, v % 3 == 1 ? C3(150, 120, 90) : cscale(c, 1.2f));
        for (int sd = -1; sd <= 1; sd += 2) PD(M_BOX, 0.12f, 0.12f, 0.06f, sd * 0.17f, 1.25f, 0.8f, c);
        lib_end(P_BEAR);
    }
    for (int v = 0; v < NVAR; v++) {   // zebras: the horse shape with black stripes, each one its own pattern
        lib_begin();
        rgb_t w = C3(240, 238, 232), bk = C3(26, 24, 24);
        P(M_BOX, 0.6f, 0.68f, 1.6f, 0, 1.25f, 0, w);
        for (int i = 0; i < 4; i++) {
            float x = i & 1 ? 0.19f : -0.19f, z = i & 2 ? 0.6f : -0.6f;
            P(M_BOX, 0.13f, 0.92f, 0.13f, x, 0.46f, z, w);
            PD(M_BOX, 0.14f, 0.06f, 0.14f, x, 0.3f + (i & 1) * 0.05f, z, bk); PD(M_BOX, 0.14f, 0.06f, 0.14f, x, 0.6f, z, bk);
        }
        int ns = 6 + v % 4;
        for (int i = 0; i < ns; i++) { float z = -0.7f + i * 1.4f / (ns - 1); PR(M_BOX, 0.62f, 0.7f, 0.07f, 0, 1.25f, z, 0, frange(-0.3f, 0.3f), 0, bk)->f |= PF_DETAIL; }
        bool graze = v % 3 == 0;
        if (graze) { PR(M_BOX, 0.28f, 0.9f, 0.38f, 0, 0.95f, 0.92f, 0, -2.2f, 0, w); PR(M_BOX, 0.24f, 0.26f, 0.58f, 0, 0.42f, 1.2f, 0, -1.3f, 0, w); }
        else {
            PR(M_BOX, 0.28f, 0.85f, 0.38f, 0, 1.72f, 0.8f, 0, -0.55f, 0, w);
            for (int i = 0; i < 3; i++) PR(M_BOX, 0.29f, 0.06f, 0.39f, 0, 1.55f + i * 0.2f, 0.7f + i * 0.12f, 0, -0.55f, 0, bk)->f |= PF_DETAIL;
            PR(M_BOX, 0.24f, 0.26f, 0.58f, 0, 2.1f, 1.12f, 0, -0.4f, 0, w);
            PR(M_BOX, 0.06f, 0.8f, 0.2f, 0, 1.85f, 0.72f, 0, -0.55f, 0, bk);   // the short upright mane
        }
        PR(M_BOX, 0.08f, 0.6f, 0.08f, 0, 1.05f, -0.85f, 0, 0.3f, 0, bk);
        lib_end(P_ZEBRA);
    }
    for (int v = 0; v < NVAR; v++) {   // giraffes: long legs, a long neck, patches
        lib_begin();
        rgb_t tan = cmix(C3(230, 196, 130), C3(214, 176, 110), frand()), pt = v % 3 == 0 ? C3(110, 60, 30) : C3(150, 90, 44);
        float lg = frange(1.8f, 2.1f);
        PR(M_BOX, 0.7f, 0.9f, 1.6f, 0, lg + 0.35f, 0, 0, -0.18f, 0, tan);
        for (int i = 0; i < 4; i++) P(M_BOX, 0.12f, lg + (i & 2 ? 0.15f : 0), 0.12f, i & 1 ? 0.22f : -0.22f, (lg + (i & 2 ? 0.15f : 0)) * 0.5f, i & 2 ? 0.6f : -0.6f, tan);
        bool reach = v % 4 != 1;
        float np = reach ? -0.3f : -0.7f, nl = 2.2f;
        PR(M_BOX, 0.24f, nl, 0.3f, 0, lg + 0.8f + nl * 0.45f * cosf(np), 0.75f + nl * 0.45f * -sinf(np), 0, np, 0, tan);
        float hy = lg + 0.8f + nl * 0.95f * cosf(np), hz = 0.75f + nl * 0.95f * -sinf(np);
        P(M_BOX, 0.22f, 0.24f, 0.55f, 0, hy, hz + 0.15f, tan);
        for (int sd = -1; sd <= 1; sd += 2) PD(M_BOX, 0.05f, 0.2f, 0.05f, sd * 0.06f, hy + 0.2f, hz, pt);   // ossicones
        for (int i = 0; i < 10; i++) PD(M_BOX, 0.72f, frange(0.18f, 0.3f), frange(0.18f, 0.3f), 0, lg + frange(0.1f, 0.7f), frange(-0.7f, 0.7f), pt)->f |= PF_DECAL;
        for (int i = 0; i < 4; i++) PR(M_BOX, 0.25f, 0.18f, 0.31f, 0, lg + 1.2f + i * 0.4f * cosf(np), 0.8f + i * 0.4f * -sinf(np), 0, np, 0, pt)->f |= PF_DETAIL;
        PD(M_BOX, 0.05f, 0.8f, 0.05f, 0, lg + 0.1f, -0.85f, tan);
        lib_end(P_GIRAFFE);
    }
    for (int v = 0; v < NVAR; v++) {   // elephants: big ears, a trunk, tusks on some
        lib_begin();
        rgb_t c = cmix(C3(140, 136, 132), C3(110, 104, 100), frand());
        float k = v < 6 ? 0.7f : 1;   // a few smaller ones
        P(M_BOX, 1.6f * k, 1.7f * k, 2.8f * k, 0, 2.1f * k, 0, c);
        for (int i = 0; i < 4; i++) P(M_CYL8, 0.55f * k, 1.4f * k, 0.55f * k, (i & 1 ? 0.5f : -0.5f) * k, 0.7f * k, (i & 2 ? 0.95f : -0.95f) * k, cscale(c, 0.95f));
        P(M_BOX, 1.1f * k, 1.2f * k, 0.9f * k, 0, 2.5f * k, 1.7f * k, c);
        for (int sd = -1; sd <= 1; sd += 2) PR(M_BOX, 0.1f * k, 1.2f * k, 0.9f * k, sd * 0.7f * k, 2.4f * k, 1.5f * k, sd * 0.4f, 0, 0, cscale(c, 0.92f));   // ears
        bool up = v % 5 == 2;
        for (int i = 0; i < 3; i++) PR(M_BOX, (0.32f - i * 0.05f) * k, 0.55f * k, (0.32f - i * 0.05f) * k, 0, (up ? 2.2f + i * 0.35f : 2.0f - i * 0.5f) * k, (2.2f + (up ? 0.25f + i * 0.2f : i * 0.08f)) * k, 0, up ? 0.9f : 0.15f, 0, c);
        if (v % 3 != 0) for (int sd = -1; sd <= 1; sd += 2) PR(M_BOX, 0.09f * k, 0.09f * k, 0.6f * k, sd * 0.25f * k, 2.0f * k, 2.3f * k, 0, -0.5f, 0, C3(240, 232, 214));
        PD(M_BOX, 0.08f * k, 0.9f * k, 0.08f * k, 0, 2.2f * k, -1.45f * k, c);
        lib_end(P_ELEPHANT);
    }
    for (int v = 0; v < NVAR; v++) {   // acacia trees: a forked trunk and a wide flat top
        lib_begin();
        rgb_t tr = cmix(C3(96, 76, 56), C3(70, 60, 50), frand()), g = cmix(C3(110, 132, 58), C3(140, 150, 70), frand());
        float h = frange(3.5f, 6.5f), w = frange(4.5f, 9.0f), lean = frange(-0.25f, 0.25f);
        PR(M_CYL6, 0.35f, h * 0.55f + 1.2f, 0.35f, 0, h * 0.275f - 0.6f, 0, 0, lean, 0, tr);
        int nb = irange(2, 3);
        for (int i = 0; i < nb; i++) {
            float a = i * 6.28f / nb + frange(-0.4f, 0.4f), r = w * 0.25f;
            float bl = h * 0.55f, tilt = frange(0.45f, 0.75f);   // branches reach up and out from the top of the trunk
            PR(M_CYL6, 0.18f, bl, 0.18f, sinf(a) * bl * 0.5f * sinf(tilt), h * 0.5f + bl * 0.5f * cosf(tilt), cosf(a) * bl * 0.5f * sinf(tilt), a, -tilt, 0, tr);
            (void)r;
        }
        int nc = irange(1, 3);
        for (int i = 0; i < nc; i++) P(M_ICO, w * frange(0.6f, 1.0f), frange(0.8f, 1.4f), w * frange(0.5f, 0.9f), frange(-1, 1) * w * 0.15f, h + frange(-0.2f, 0.6f), frange(-1, 1) * w * 0.15f, cscale(g, frange(0.9f, 1.1f)));
        lib_end(P_ACACIA);
    }
}

// ---------- farm buildings with more variety: barns, silos and grain bins, water towers, windmills, long field fences
static void build_farm(void) {
    for (int v = 0; v < NVAR; v++) {   // barns: gable or gambrel roofs, many colors and sizes, now and then a cupola or a lean-to
        lib_begin();
        static const rgb_t BC[7] = {C3(160, 40, 36), C3(150, 36, 40), C3(236, 232, 222), C3(120, 120, 124), C3(70, 110, 70), C3(130, 96, 66), C3(210, 180, 90)};
        rgb_t c = BC[v % 7], trim = v % 7 == 2 ? C3(160, 40, 36) : C3(240, 240, 236), roof = frand() < 0.5f ? C3(80, 80, 84) : frand() < 0.5f ? C3(150, 150, 156) : C3(110, 50, 40);
        float w = frange(8, 13), d = frange(12, 20), h = frange(4, 6);
        P(M_BOX, w, h, d, 0, h * 0.5f, 0, c)->role = 1;
        if (v & 1) {   // gambrel: a steep lower roof and a shallow top
            P(M_ROOF, w + 0.6f, 2.2f, d + 0.6f, 0, h + 1.1f, 0, roof)->role = 2 | RL_DARK;
            P(M_ROOF, w * 0.62f, 1.6f, d + 0.6f, 0, h + 2.6f, 0, roof)->role = 2 | RL_DARK;
        } else P(M_ROOF, w + 0.6f, w * 0.35f, d + 0.6f, 0, h + w * 0.175f, 0, roof)->role = 2 | RL_DARK;
        P(M_BOX, w * 0.4f, h * 0.8f, 0.2f, 0, h * 0.4f, d * 0.5f + 0.05f, trim)->role = 3 | RL_SOFT;
        PD(M_BOX, w * 0.38f, 0.15f, 0.22f, 0, h * 0.4f, d * 0.5f + 0.07f, c);   // the X on the door
        PD(M_BOX, 1.6f, 1.4f, 0.2f, 0, h + 0.9f, d * 0.5f + 0.06f, trim);   // hay loft door
        if (frand() < 0.4f) { P(M_BOX, 1.4f, 1.2f, 1.4f, 0, h + w * 0.35f + 0.5f, 0, trim); P(M_PYR, 1.8f, 1.0f, 1.8f, 0, h + w * 0.35f + 1.6f, 0, roof); }
        if (frand() < 0.4f) { float s = frand() < 0.5f ? -1 : 1; PR(M_WEDGE, 4, 2.6f, d * 0.8f, s * (w * 0.5f + 2), 1.3f, 0, s > 0 ? 0 : PI_F, 0, 0, cscale(c, 0.9f))->role = 1; }
        lib_end(P_BARN);
    }
    for (int v = 0; v < NVAR; v++) {   // silos and grain bins
        lib_begin();
        int k = v % 5;
        if (k == 4) {   // a row of round metal grain bins
            int n = 1 + v % 3;
            for (int i = 0; i < n; i++) {
                float r = frange(5, 7), h = frange(5, 8), x = (i - (n - 1) * 0.5f) * (r + 1);
                P(M_CYL12, r, h, r, x, h * 0.5f, 0, C3(196, 200, 206));
                P(M_CONE6, r * 1.05f, r * 0.35f, r * 1.05f, x, h + r * 0.17f, 0, C3(176, 180, 186));
                for (int b = 1; b < 4; b++) PD(M_CYL12, r * 1.01f, 0.1f, r * 1.01f, x, h * b / 4, 0, C3(150, 154, 160));
            }
        } else {
            float h = frange(9, 18), r = frange(3.8f, 5.2f);
            rgb_t c = k == 0 ? C3(206, 204, 196) : k == 1 ? C3(40, 60, 110) : k == 2 ? C3(170, 60, 50) : C3(190, 194, 200);
            P(M_CYL8, r, h, r, 0, h * 0.5f, 0, c)->role = 1 | RL_SOFT;
            if (k == 1 || frand() < 0.5f) P(M_ICO, r * 1.02f, r * 0.55f, r * 1.02f, 0, h, 0, C3(200, 204, 210));
            else P(M_CONE6, r * 1.1f, r * 0.5f, r * 1.1f, 0, h + r * 0.25f, 0, C3(150, 150, 156));
            for (int b = 1; b < 5; b++) PD(M_CYL8, r * 1.01f, 0.12f, r * 1.01f, 0, h * b / 5, 0, cscale(c, 0.8f));
            PD(M_BOX, 0.4f, h, 0.1f, 0, h * 0.5f, r * 0.5f + 0.05f, C3(120, 120, 124));   // ladder cage
        }
        lib_end(P_SILO);
    }
    for (int v = 0; v < NVAR; v++) {   // water towers: four legs and a drum, a single column with a ball, or a tall stem
        lib_begin();
        static const rgb_t TC[5] = {C3(206, 210, 214), C3(110, 170, 220), C3(186, 190, 196), C3(180, 140, 100), C3(236, 232, 222)};
        rgb_t c = TC[v % 5], band = rnd_paint();
        int k = v % 3;
        float H = frange(13, 22);
        if (k == 0) {
            for (int i = 0; i < 4; i++) PR(M_BOX, 0.3f, H - 2, 0.3f, (i & 1 ? 2.2f : -2.2f), (H - 2) * 0.5f, (i & 2 ? 2.2f : -2.2f), 0, (i & 2 ? -0.08f : 0.08f), (i & 1 ? -0.08f : 0.08f), C3(150, 150, 156));
            P(M_CYL8, 6.5f, 4, 6.5f, 0, H, 0, c)->role = 1 | RL_SOFT;
            P(M_CONE6, 7, 2.2f, 7, 0, H + 3.1f, 0, cscale(c, 0.8f))->role = 2 | RL_DARK;
            PD(M_CYL8, 6.6f, 1.0f, 6.6f, 0, H, 0, band);
        } else if (k == 1) {
            P(M_CYL8, 1.6f, H, 1.6f, 0, H * 0.5f, 0, c);
            P(M_ICO, 7.5f, 6.5f, 7.5f, 0, H + 2.5f, 0, c)->role = 1 | RL_SOFT;
            PD(M_CYL8, 7.0f, 1.0f, 7.0f, 0, H + 2.5f, 0, band);
        } else {
            P(M_CONE6, 5, H, 5, 0, H * 0.5f, 0, c);
            P(M_CYL12, 9, 3.5f, 9, 0, H + 1.5f, 0, c)->role = 1 | RL_SOFT;
            P(M_CONE6, 9.2f, 1.6f, 9.2f, 0, H + 4.0f, 0, cscale(c, 0.85f));
        }
        lib_end(P_WTOWER);
    }
#define WM_TURN(a) (a)   // a blade points straight out from the hub
    for (int v = 0; v < NVAR; v++) {   // windmills: farm windpumps, old sail windmills and tall white turbines
        lib_begin();
        int k = v % 3;
        if (k == 0) {
            float h = frange(8, 12);
            int nb = 12 + (v % 4) * 2;
            for (int i = 0; i < 4; i++) PR(M_BOX, 0.15f, h, 0.15f, i & 1 ? 0.8f : -0.8f, h * 0.5f, i & 2 ? 0.8f : -0.8f, 0, i & 2 ? -0.06f : 0.06f, i & 1 ? -0.06f : 0.06f, C3(150, 150, 154));
            for (int i = 0; i < nb; i++) { float a = i * 6.2832f / nb; PR(M_BOX, 0.25f, 1.4f, 0.04f, sinf(a) * 1.1f, h + cosf(a) * 1.1f, 0.6f, 0, 0, WM_TURN(a), C3(230, 230, 226)); }
            P(M_BOX, 0.1f, 0.6f, 2.4f, 0, h, -1.2f, frand() < 0.5f ? C3(200, 60, 50) : C3(230, 230, 226));
        } else if (k == 1) {
            rgb_t c = frand() < 0.5f ? C3(236, 232, 222) : C3(150, 110, 80);
            P(M_CONE6, 6, 10, 6, 0, 5, 0, c)->role = 1;
            P(M_PYR, 3.6f, 2.2f, 3.6f, 0, 10.4f, 0, C3(70, 60, 54));
            for (int i = 0; i < 4; i++) { float a = i * 1.5708f + 0.4f; PR(M_BOX, 1.4f, 7, 0.08f, sinf(a) * 3.6f, 10 + cosf(a) * 3.6f, 2.2f, 0, 0, WM_TURN(a), C3(210, 200, 180)); }
            PD(M_BOX, 1.1f, 2, 0.1f, 0, 1, 2.6f, C3(80, 50, 30));
        } else {
            float h = frange(30, 42);
            P(M_CONE6, 2.2f, h, 2.2f, 0, h * 0.5f, 0, C3(240, 242, 244));
            P(M_BOX, 1.6f, 1.6f, 4, 0, h, 0.6f, C3(236, 238, 240));
            for (int i = 0; i < 3; i++) { float a = i * 2.0944f + v * 0.3f; PR(M_BOX, 1.0f, 15, 0.15f, sinf(a) * 7.5f, h + cosf(a) * 7.5f, 2.7f, 0, 0, WM_TURN(a), C3(244, 244, 246)); }
        }
        lib_end(P_WINDMILL);
    }
    for (int v = 0; v < 8; v++) {   // long field fences: rails, wire, white boards, stone walls, hedges
        lib_begin();
        int k = v % 5;
        if (k == 3) { rgb_t s = cmix(C3(150, 146, 136), C3(120, 116, 108), frand()); P(M_BOX, 7.6f, 1.0f, 0.6f, 0, 0.5f, 0, s); PD(M_BOX, 7.6f, 0.15f, 0.7f, 0, 1.05f, 0, cscale(s, 0.85f)); }
        else if (k == 4) P(M_BOX, 7.6f, 1.4f, 0.9f, 0, 0.7f, 0, cmix(C3(60, 110, 50), C3(80, 130, 60), frand()));
        else {
            rgb_t c = k == 1 ? C3(240, 240, 236) : k == 2 ? C3(110, 86, 60) : C3(130, 100, 70);
            for (int i = -2; i <= 2; i++) P(M_BOX, 0.15f, 1.3f, 0.15f, i * 1.9f, 0.65f, 0, c);
            if (k == 2) for (int r = 0; r < 3; r++) P(M_BOX, 7.6f, 0.03f, 0.03f, 0, 0.4f + r * 0.35f, 0, C3(150, 150, 154));
            else { P(M_BOX, 7.6f, 0.14f, 0.08f, 0, 1.0f, 0, c); P(M_BOX, 7.6f, 0.14f, 0.08f, 0, 0.6f, 0, c); if (k == 1) P(M_BOX, 7.6f, 0.14f, 0.08f, 0, 0.25f, 0, c); }
        }
        lib_end(P_FFENCE);
    }
}

// ---------- prizes: 32 things to find, each one checked off the Found list the first time
#define NPRIZE 256
#define NPRIZE1 32
static const char *const PRIZE_NAME1[NPRIZE1] = {
    "Rubber Duck", "Donut", "Trophy", "Beach Ball", "Gumball Machine", "Garden Gnome", "Ice Cream Cone", "Pineapple",
    "Disco Ball", "Teddy Bear", "Gift Box", "Telescope", "Birthday Cake", "Snow Globe", "Toy Robot", "Toy Rocket",
    "Lava Lamp", "Jukebox", "Hot Air Balloon", "Watermelon", "Cupcake", "Alarm Clock", "Globe", "Rain Boot",
    "Spinning Top", "Lighthouse", "Pizza Slice", "Teapot", "Piggy Bank", "Acorn", "Rubber Ball Pile", "Kite"};
#include "gr_prizes2.inc"
static const char *prize_name(int k) { return k < NPRIZE1 ? PRIZE_NAME1[k] : PRIZE_NAME2[(k - NPRIZE1) % 224]; }
static void build_prizes(void) {
    for (int v = 0; v < NPRIZE; v++) {
        if (v >= NPRIZE1) { lib_begin(); build_prize2(v - NPRIZE1); lib_end(P_PRIZE); continue; }
        lib_begin();
        rgb_t W = C3(244, 242, 236), R = C3(220, 50, 50), Y = C3(250, 210, 40), B = C3(60, 120, 220), G = C3(60, 170, 80), PK = C3(240, 150, 190), BR = C3(130, 84, 50), GO = C3(236, 190, 60), K = C3(30, 30, 34), S = C3(200, 204, 212);
        switch (v) {
        case 0: P(M_ICO, 1.6f, 1.1f, 2.0f, 0, 0.6f, 0, Y); P(M_ICO, 1.0f, 1.0f, 1.0f, 0, 1.5f, 0.6f, Y); P(M_BOX, 0.5f, 0.2f, 0.5f, 0, 1.4f, 1.2f, C3(250, 130, 30)); PD(M_BOX, 0.9f, 0.15f, 0.15f, 0, 1.7f, 0.95f, K); break;
        case 1: for (int i = 0; i < 8; i++) { float a = i * 0.785f; PR(M_BOX, 0.9f, 0.6f, 0.75f, sinf(a) * 0.8f, 0.3f, cosf(a) * 0.8f, a, 0, 0, C3(210, 160, 90)); PR(M_BOX, 0.85f, 0.15f, 0.7f, sinf(a) * 0.8f, 0.62f, cosf(a) * 0.8f, a, 0, 0, PK); } for (int i = 0; i < 6; i++) PD(M_BOX, 0.18f, 0.06f, 0.06f, sinf(i * 1.1f) * 0.8f, 0.7f, cosf(i * 1.1f) * 0.8f, i & 1 ? B : Y); break;
        case 2: P(M_BOX, 1.0f, 0.3f, 1.0f, 0, 0.15f, 0, K); P(M_CYL8, 0.25f, 0.8f, 0.25f, 0, 0.7f, 0, GO); P(M_CYL8, 1.1f, 1.0f, 1.1f, 0, 1.55f, 0, GO); for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.12f, 0.6f, 0.12f, s * 0.7f, 1.6f, 0, GO); break;
        case 3: P(M_ICO, 1.6f, 1.6f, 1.6f, 0, 0.8f, 0, W); PD(M_BOX, 0.3f, 1.62f, 1.62f, 0, 0.8f, 0, R); PD(M_BOX, 1.62f, 1.62f, 0.3f, 0, 0.8f, 0, B); PD(M_BOX, 1.62f, 0.3f, 1.62f, 0, 0.8f, 0, Y); break;
        case 4: P(M_BOX, 1.0f, 0.9f, 1.0f, 0, 0.45f, 0, R); P(M_ICO, 1.3f, 1.3f, 1.3f, 0, 1.5f, 0, C3(200, 230, 250)); for (int i = 0; i < 6; i++) PD(M_ICO, 0.3f, 0.3f, 0.3f, sinf(i) * 0.5f, 1.3f + (i % 3) * 0.2f, cosf(i) * 0.5f, i & 1 ? Y : i % 3 ? G : B); P(M_CYL8, 0.5f, 0.3f, 0.5f, 0, 2.2f, 0, R); break;
        case 5: P(M_CONE6, 1.0f, 1.2f, 1.0f, 0, 0.6f, 0, B); P(M_ICO, 0.6f, 0.6f, 0.6f, 0, 1.4f, 0, C3(240, 190, 160)); P(M_BOX, 0.5f, 0.5f, 0.3f, 0, 1.15f, 0.25f, W); P(M_CONE6, 0.7f, 1.0f, 0.7f, 0, 2.1f, 0, R); break;
        case 6: PR(M_CONE6, 0.8f, 1.5f, 0.8f, 0, 0.75f, 0, 0, 0, PI_F, C3(220, 170, 100)); P(M_ICO, 0.95f, 0.85f, 0.95f, 0, 1.75f, 0, PK); P(M_ICO, 0.8f, 0.7f, 0.8f, 0, 2.4f, 0, C3(120, 70, 40)); PD(M_ICO, 0.25f, 0.25f, 0.25f, 0, 2.85f, 0, R); break;
        case 7: P(M_ICO, 1.1f, 1.6f, 1.1f, 0, 0.8f, 0, C3(220, 170, 50)); for (int i = 0; i < 5; i++) PR(M_BOX, 0.15f, 1.0f, 0.4f, 0, 1.9f, 0, i * 0.63f, 0.4f, 0, G); break;
        case 8: P(M_CYL6, 0.1f, 1.2f, 0.1f, 0, 0.6f, 0, K); P(M_ICO, 1.4f, 1.4f, 1.4f, 0, 1.9f, 0, S)->f |= PF_LIT; break;
        case 9: P(M_ICO, 1.2f, 1.3f, 1.0f, 0, 0.65f, 0, BR); P(M_ICO, 0.9f, 0.9f, 0.9f, 0, 1.6f, 0, BR); for (int s = -1; s <= 1; s += 2) { P(M_ICO, 0.35f, 0.35f, 0.25f, s * 0.38f, 2.0f, 0, BR); P(M_ICO, 0.35f, 0.5f, 0.35f, s * 0.6f, 0.9f, 0.1f, BR); } PD(M_ICO, 0.35f, 0.3f, 0.3f, 0, 1.5f, 0.4f, C3(220, 190, 150)); break;
        case 10: P(M_BOX, 1.4f, 1.2f, 1.4f, 0, 0.6f, 0, B); PD(M_BOX, 1.42f, 1.22f, 0.25f, 0, 0.6f, 0, R); PD(M_BOX, 0.25f, 1.22f, 1.42f, 0, 0.6f, 0, R); for (int s = -1; s <= 1; s += 2) PR(M_BOX, 0.5f, 0.3f, 0.2f, s * 0.25f, 1.35f, 0, 0, 0, s * 0.5f, R); break;
        case 11: for (int i = 0; i < 3; i++) PR(M_BOX, 0.08f, 1.4f, 0.08f, sinf(i * 2.1f) * 0.35f, 0.65f, cosf(i * 2.1f) * 0.35f, 0, cosf(i * 2.1f) * 0.25f, -sinf(i * 2.1f) * 0.25f, K); PR(M_CYL8, 0.35f, 1.8f, 0.35f, 0, 1.5f, 0, 0, 1.0f, 0, W); break;
        case 12: P(M_CYL12, 1.8f, 0.6f, 1.8f, 0, 0.3f, 0, PK); P(M_CYL12, 1.3f, 0.5f, 1.3f, 0, 0.85f, 0, W); for (int i = 0; i < 5; i++) { P(M_CYL6, 0.06f, 0.4f, 0.06f, sinf(i * 1.26f) * 0.4f, 1.3f, cosf(i * 1.26f) * 0.4f, i & 1 ? B : Y); PD(M_ICO, 0.08f, 0.12f, 0.08f, sinf(i * 1.26f) * 0.4f, 1.55f, cosf(i * 1.26f) * 0.4f, C3(255, 200, 80))->f |= PF_GLOW; } break;
        case 13: P(M_CYL8, 1.3f, 0.4f, 1.3f, 0, 0.2f, 0, BR); P(M_ICO, 1.5f, 1.5f, 1.5f, 0, 1.15f, 0, C3(200, 230, 250)); P(M_CONE6, 0.5f, 0.7f, 0.5f, 0, 0.9f, 0, G); break;
        case 14: P(M_BOX, 0.9f, 1.0f, 0.6f, 0, 0.9f, 0, S); P(M_BOX, 0.6f, 0.5f, 0.5f, 0, 1.65f, 0, S); PD(M_BOX, 0.4f, 0.12f, 0.05f, 0, 1.7f, 0.26f, C3(80, 220, 255))->f |= PF_GLOW; for (int s = -1; s <= 1; s += 2) { P(M_BOX, 0.2f, 0.4f, 0.2f, s * 0.25f, 0.2f, 0, K); P(M_BOX, 0.15f, 0.6f, 0.15f, s * 0.55f, 0.9f, 0, K); } P(M_CYL6, 0.04f, 0.4f, 0.04f, 0, 2.1f, 0, R); break;
        case 15: P(M_CYL8, 0.7f, 2.0f, 0.7f, 0, 1.2f, 0, W); P(M_CONE6, 0.7f, 0.8f, 0.7f, 0, 2.6f, 0, R); for (int i = 0; i < 3; i++) PR(M_WEDGE, 0.08f, 0.7f, 0.6f, sinf(i * 2.1f) * 0.4f, 0.4f, cosf(i * 2.1f) * 0.4f, i * 2.1f, 0, 0, R); PD(M_CYL8, 0.3f, 0.06f, 0.3f, 0, 1.6f, 0.33f, B); break;
        case 16: P(M_CONE6, 0.8f, 0.5f, 0.8f, 0, 0.25f, 0, S); P(M_CYL8, 0.6f, 1.6f, 0.6f, 0, 1.3f, 0, C3(160, 60, 200))->f |= PF_GLOW; PD(M_ICO, 0.3f, 0.4f, 0.3f, 0, 1.4f, 0, C3(255, 140, 60))->f |= PF_GLOW; P(M_CONE6, 0.5f, 0.4f, 0.5f, 0, 2.3f, 0, S); break;
        case 17: P(M_BOX, 1.4f, 1.8f, 0.8f, 0, 0.9f, 0, C3(180, 90, 50)); P(M_CYL12, 1.4f, 0.8f, 0.8f, 0, 1.8f, 0, C3(180, 90, 50)); PD(M_BOX, 1.0f, 0.8f, 0.05f, 0, 1.3f, 0.41f, C3(255, 200, 120))->f |= PF_GLOW; PD(M_BOX, 1.2f, 0.12f, 0.06f, 0, 0.7f, 0.41f, C3(80, 220, 255))->f |= PF_GLOW; break;
        case 18: P(M_ICO, 1.8f, 2.0f, 1.8f, 0, 2.6f, 0, R); PD(M_ICO, 1.82f, 0.5f, 1.82f, 0, 2.6f, 0, Y); P(M_BOX, 0.7f, 0.5f, 0.7f, 0, 0.25f, 0, BR); for (int i = 0; i < 4; i++) P(M_BOX, 0.03f, 1.2f, 0.03f, i & 1 ? 0.3f : -0.3f, 1.0f, i & 2 ? 0.3f : -0.3f, K); break;
        case 19: P(M_WEDGE, 1.8f, 1.0f, 0.5f, 0, 0.5f, 0, C3(240, 70, 80)); PD(M_BOX, 1.8f, 0.15f, 0.52f, 0, 0.07f, 0, G); for (int i = 0; i < 4; i++) PD(M_BOX, 0.08f, 0.12f, 0.53f, -0.4f + i * 0.27f, 0.35f, 0, K); break;
        case 20: P(M_CONE6, 1.1f, 0.8f, 1.1f, 0, 0.4f, 0, PK); P(M_ICO, 1.2f, 0.8f, 1.2f, 0, 1.0f, 0, W); PD(M_ICO, 0.3f, 0.3f, 0.3f, 0, 1.45f, 0, R); break;
        case 21: P(M_CYL12, 1.4f, 1.4f, 0.5f, 0, 0.9f, 0, R); PD(M_CYL12, 1.2f, 1.2f, 0.06f, 0, 0.9f, 0.26f, W); PD(M_BOX, 0.06f, 0.45f, 0.08f, 0, 1.1f, 0.3f, K); PD(M_BOX, 0.35f, 0.06f, 0.08f, 0.15f, 0.9f, 0.3f, K); for (int s = -1; s <= 1; s += 2) { P(M_ICO, 0.45f, 0.35f, 0.3f, s * 0.45f, 1.65f, 0, S); P(M_BOX, 0.08f, 0.3f, 0.08f, s * 0.4f, 0.15f, 0, K); } break;
        case 22: P(M_CYL8, 0.7f, 0.2f, 0.7f, 0, 0.1f, 0, BR); P(M_CYL6, 0.08f, 0.6f, 0.08f, 0, 0.4f, 0, GO); P(M_ICO, 1.3f, 1.3f, 1.3f, 0, 1.35f, 0, B); for (int i = 0; i < 3; i++) PD(M_ICO, 0.6f, 0.5f, 0.6f, sinf(i * 2.0f) * 0.38f, 1.3f + (i - 1) * 0.3f, cosf(i * 2.0f) * 0.38f, G); break;
        case 23: P(M_BOX, 0.6f, 1.4f, 0.7f, 0, 0.7f, -0.2f, Y); P(M_BOX, 0.6f, 0.4f, 1.1f, 0, 0.2f, 0.1f, Y); PD(M_BOX, 0.62f, 0.12f, 1.12f, 0, 0.06f, 0.1f, K); break;
        case 24: P(M_CONE6, 1.3f, 0.8f, 1.3f, 0, 0.8f, 0, R); PR(M_CONE6, 1.3f, 0.5f, 1.3f, 0, 0.25f, 0, 0, 0, PI_F, Y); P(M_CYL6, 0.1f, 0.6f, 0.1f, 0, 1.4f, 0, K); PD(M_CYL12, 1.32f, 0.12f, 1.32f, 0, 0.55f, 0, B); break;
        case 25: P(M_CONE6, 1.2f, 2.8f, 1.2f, 0, 1.4f, 0, W); PD(M_CONE6, 1.0f, 0.5f, 1.0f, 0, 1.6f, 0, R); PD(M_CONE6, 0.8f, 0.5f, 0.8f, 0, 2.4f, 0, R); P(M_BOX, 0.6f, 0.5f, 0.6f, 0, 3.0f, 0, Y)->f |= PF_GLOW; P(M_PYR, 0.8f, 0.4f, 0.8f, 0, 3.45f, 0, R); break;
        case 26: P(M_WEDGE, 1.6f, 0.15f, 1.0f, 0, 0.1f, 0, C3(240, 200, 100)); PD(M_BOX, 1.5f, 0.06f, 0.15f, 0.05f, 0.18f, -0.45f, C3(200, 140, 70)); for (int i = 0; i < 4; i++) PD(M_CYL8, 0.25f, 0.04f, 0.25f, -0.4f + i * 0.25f, 0.2f, (i & 1) * 0.2f - 0.1f, R); break;
        case 27: P(M_ICO, 1.4f, 1.1f, 1.4f, 0, 0.6f, 0, W); P(M_CYL8, 0.3f, 0.15f, 0.3f, 0, 1.2f, 0, W); PR(M_BOX, 0.15f, 0.15f, 0.8f, 0, 0.8f, 0.85f, 0, 0.6f, 0, W); PR(M_BOX, 0.12f, 0.6f, 0.12f, 0, 0.7f, -0.8f, 0, 0, 0, W); for (int i = 0; i < 3; i++) PD(M_ICO, 0.25f, 0.25f, 0.25f, sinf(i * 2.1f) * 0.6f, 0.7f, cosf(i * 2.1f) * 0.6f, B); break;
        case 28: P(M_ICO, 1.0f, 0.9f, 1.4f, 0, 0.7f, 0, PK); P(M_CYL8, 0.45f, 0.3f, 0.45f, 0, 0.7f, 0.7f, PK); for (int i = 0; i < 4; i++) P(M_BOX, 0.15f, 0.3f, 0.15f, i & 1 ? 0.25f : -0.25f, 0.15f, i & 2 ? 0.35f : -0.35f, PK); PD(M_BOX, 0.3f, 0.04f, 0.1f, 0, 1.15f, 0, K); break;
        case 29: P(M_ICO, 1.0f, 1.2f, 1.0f, 0, 0.6f, 0, C3(170, 110, 60)); P(M_ICO, 1.15f, 0.5f, 1.15f, 0, 1.25f, 0, C3(110, 80, 50)); P(M_CYL6, 0.08f, 0.3f, 0.08f, 0, 1.6f, 0, C3(90, 60, 40)); break;
        case 30: for (int i = 0; i < 7; i++) P(M_ICO, 0.7f, 0.7f, 0.7f, sinf(i * 1.8f) * 0.5f * (i > 0), 0.35f + (i > 4) * 0.55f, cosf(i * 1.8f) * 0.5f * (i > 0), i % 4 == 0 ? R : i % 4 == 1 ? B : i % 4 == 2 ? Y : G); break;
        default: PR(M_BOX, 1.4f, 1.8f, 0.06f, 0, 2.0f, 0, 0, 0, 0.785f, R); PD(M_BOX, 1.42f, 0.1f, 0.08f, 0, 2.0f, 0, Y); PD(M_BOX, 0.1f, 1.82f, 0.08f, 0, 2.0f, 0, Y); P(M_CYL6, 0.05f, 2.2f, 0.05f, 0, 1.0f, 0, K); for (int i = 0; i < 4; i++) PD(M_BOX, 0.25f, 0.12f, 0.05f, 0, 0.9f - i * 0.25f, 0, i & 1 ? B : G); break;
        }
        lib_end(P_PRIZE);
    }
}

// ---------- placing farm life, fences and prizes in a new piece of land
static float life_road_off(float x, float z) { return road_dist(x, z, NULL); }
static Obj *life_add(Chunk *c, int type, float x, float z, float yaw, float sc, int var) {
    if (x < c->cx * CHUNK || x >= c->cx * CHUNK + CHUNK || z < c->cz * CHUNK || z >= c->cz * CHUNK + CHUNK) return NULL;
    if (ground_h(x, z) < 0.6f || deck_h(x, z) > -1e8f) return NULL;
    force_var = var;
    Obj *o = chunk_add(c, type, x, z, yaw, sc, 0);
    force_var = -1;
    return o;
}
static int herd_kind(float r) { return r < 0.45f ? P_COW : r < 0.75f ? P_SHEEP : r < 0.9f ? P_HORSE : P_GOAT; }
static void herd(Chunk *c, int type, float cx, float cz, int n, float spread) {
    float base = gf() * 6.28f;
    for (int i = 0; i < n; i++) {
        float a = gf() * 6.28f, d = sqrtf(gf()) * spread;
        float sc = gf() < 0.15f ? 0.55f + gf() * 0.15f : 0.8f + gf() * 0.4f;   // now and then a young one
        Obj *o = life_add(c, type, cx + sinf(a) * d, cz + cosf(a) * d, base + (gf() - 0.5f) * 1.6f, sc, -1);
        (void)o;
    }
}
static void field_fences(Chunk *c, float x0, float z0) {
    for (int row = (int)floorf(z0 / 56); row * 56.0f < z0 + CHUNK; row++) {
        float w = 36 + (hash2((uint32_t)row, wseed + 5) % 5) * 14;
        float zl = row * 56.0f;
        if (zl >= z0) for (int i = (int)ceilf((x0 - 3.8f) / 7.6f); i * 7.6f + 3.8f < x0 + CHUNK; i++) {   // the edge between two rows of fields
            float x = i * 7.6f + 3.8f;
            uint32_t f = (uint32_t)(int)floorf((x + row * 23.0f) / w);
            uint32_t hf = hash3(f, (uint32_t)row, wseed + 71);
            if (hf % 3 == 0 || hash3((uint32_t)i, (uint32_t)row, wseed + 77) % 9 == 0) continue;   // not every field, and a gate gap now and then
            BMix bm; biome_mix(x, zl, &bm);
            if (bm.dom != B_PLAINS || bm.w[B_PLAINS] < 0.7f || life_road_off(x, zl) < ROAD_HW + 4) continue;
            life_add(c, P_FFENCE, x, zl, 0, 1, (int)(hf >> 8) % 5);
        }
        for (int k = (int)floorf((x0 + row * 23.0f) / w); k * w - row * 23.0f < x0 + CHUNK; k++) {   // the edges between fields in a row
            float xl = k * w - row * 23.0f;
            if (xl < x0) continue;
            uint32_t hf = hash3((uint32_t)k, (uint32_t)row, wseed + 73);
            if (hf % 3 == 0) continue;
            for (int j = 0; j < 7; j++) {
                float z = zl + 3.8f + j * 7.6f;
                if (z < z0 || z >= z0 + CHUNK || hash3((uint32_t)k, (uint32_t)j, (uint32_t)row) % 9 == 0) continue;
                BMix bm; biome_mix(xl, z, &bm);
                if (bm.dom != B_PLAINS || bm.w[B_PLAINS] < 0.7f || life_road_off(xl, z) < ROAD_HW + 4) continue;
                life_add(c, P_FFENCE, xl, z, PI_F / 2, 1, (int)(hf >> 8) % 5);
            }
        }
    }
}
static void farmstead(Chunk *c, float x0, float z0) {   // a barn facing the road, silos beside it, a house, hay, and a pen with animals behind
    RoadHit rh;
    float cx = x0 + CHUNK * 0.5f, cz = z0 + CHUNK * 0.5f;
    if (road_dist(cx, cz, &rh) > 50) return;
    float tx, tz;
    v3 p;
    road_point(rh.axis, rh.idx, (!(rh.axis & 1) ? cz : cx) + (gf() - 0.5f) * 30, &p, &tx, &tz);
    float nx = tz * rh.side, nz = -tx * rh.side, face = atan2f(-nx, -nz);
#define AT(a, o) p.x + tx * (a) + nx * (o), p.z + tz * (a) + nz * (o)
    life_add(c, P_BARN, AT(0, 26), face, 1, -1);
    int ns = 1 + (int)(gf() * 3);
    for (int i = 0; i < ns; i++) life_add(c, P_SILO, AT(13 + i * 8, 28 + gf() * 3), face, 1, -1);
    if (gf() < 0.6f) life_add(c, P_HOUSE, AT(-20, 20), face, 1, -1);
    for (int i = 0; i < 3; i++) life_add(c, P_HAY, AT(-8 + gf() * 6, 16 + gf() * 6), gf() * 6.28f, 1, -1);
    float pa = (gf() - 0.5f) * 10, po = 50;
    int fv = (int)(gf() * 3);
    for (int s = 0; s < 4; s++) for (int h = -1; h <= 1; h += 2) {   // the pen: four sides of two long fence pieces
        float a = pa, o = po;
        if (s < 2) { a += h * 3.8f; o += (s ? 7.6f : -7.6f); } else { o += h * 3.8f; a += (s == 3 ? 7.6f : -7.6f); }
        life_add(c, P_FFENCE, AT(a, o), face + (s < 2 ? 0 : PI_F / 2) + atan2f(tx, tz) - face, 1, fv);
    }
    static const uint8_t PEN[4] = {P_PIG, P_GOAT, P_SHEEP, P_HORSE};
    int t = PEN[(int)(gf() * 4)], n = 3 + (int)(gf() * 4);
    for (int i = 0; i < n; i++) life_add(c, t, AT(pa + (gf() - 0.5f) * 11, po + (gf() - 0.5f) * 11), gf() * 6.28f, t == P_HORSE ? 0.85f + gf() * 0.3f : 0.7f + gf() * 0.5f, -1);
    for (int i = 0, nd = gf() < 0.6f ? 1 + (int)(gf() * 2) : 0; i < nd; i++) life_add(c, P_DOG, AT(-6 + gf() * 10, 12 + gf() * 6), gf() * 6.28f, 0.85f + gf() * 0.35f, -1);   // the farm dogs
    if (gf() < 0.5f) life_add(c, P_CAT, AT(-14 + gf() * 4, 18 + gf() * 4), gf() * 6.28f, 1.6f + gf() * 0.8f, -1);   // a big barn cat
#undef AT
}
// A giant: now and then out in the open fields a really big animal stands far from the road. Come near and it runs off and is gone.
static void giant_spawn(Chunk *c, int dom, float x0, float z0, bool sav) {
    static float chance = -1;
    if (chance < 0) chance = getenv("GR_GIANTS") ? 0.3f : 0.012f;   // test: many giants
    if (gf() > chance) return;
    float x = x0 + 10 + gf() * (CHUNK - 20), z = z0 + 10 + gf() * (CHUNK - 20);
    if (road_dist(x, z, NULL) < 70) return;
    static const uint8_t FIELD[6] = {P_COW, P_HORSE, P_SHEEP, P_CAT, P_DOG, P_RABBIT}, SAV[5] = {P_ELEPHANT, P_GIRAFFE, P_ZEBRA, P_OSTRICH, P_CAT};
    int t = sav ? SAV[(int)(gf() * 5)] : FIELD[(int)(gf() * 6)];
    float sc = (t == P_ELEPHANT || t == P_GIRAFFE ? 5 : t == P_RABBIT ? 20 : t == P_CAT || t == P_DOG ? 15 : 11) * (0.85f + gf() * 0.3f);   // as tall as a building
    add_free = true;
    life_add(c, t, x, z, gf() * 6.28f, sc, -1);
    add_free = false;
    (void)dom;
}
static void life_spawn(Chunk *c, int dom, float x0, float z0, bool woods, float rd) {
    float mx = x0 + CHUNK * 0.5f, mz = z0 + CHUNK * 0.5f;
    if (dom == B_PLAINS) {
        field_fences(c, x0, z0);
        if (rd < 45 && gf() < 0.22f) farmstead(c, x0, z0);
        else if (gf() < 0.55f) {   // a herd out in a field
            float x = x0 + 8 + gf() * (CHUNK - 16), z = z0 + 8 + gf() * (CHUNK - 16), d = road_dist(x, z, NULL);
            if (d > 14) herd(c, gf() < 0.05f ? P_LLAMA : herd_kind(gf()), x, z, 3 + (int)(gf() * 7), 5 + gf() * 6);
        }
        if (gf() < 0.2f) herd(c, P_RABBIT, x0 + gf() * CHUNK, z0 + gf() * CHUNK, 1 + (int)(gf() * 3), 4);
        giant_spawn(c, dom, x0, z0, false);
    } else if (dom == B_FOREST || dom == B_MOUNT) {
        if (gf() < 0.25f) {   // deer, and in the mountains now and then a moose
            float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK;
            if (road_dist(x, z, NULL) > 10) {
                int n = 1 + (int)(gf() * 4);
                for (int i = 0; i < n; i++) {
                    int v = dom == B_MOUNT && gf() < 0.3f ? (int)(gf() * 4) : 4 + (int)(gf() * (NVAR - 4));
                    life_add(c, P_DEER, x + (gf() - 0.5f) * 10, z + (gf() - 0.5f) * 10, gf() * 6.28f, 0.8f + gf() * 0.35f, v);
                }
            }
        }
        if (woods && gf() < 0.2f) herd(c, P_RABBIT, x0 + gf() * CHUNK, z0 + gf() * CHUNK, 1 + (int)(gf() * 2), 3);
        if (gf() < (dom == B_MOUNT ? 0.06f : 0.08f)) { float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK; if (road_dist(x, z, NULL) > 16) life_add(c, P_BEAR, x, z, gf() * 6.28f, 0.8f + gf() * 0.4f, -1); }
        if (dom == B_MOUNT && gf() < 0.12f) { float x = x0 + gf() * CHUNK, z = z0 + gf() * CHUNK; if (road_dist(x, z, NULL) > 12) herd(c, P_LLAMA, x, z, 2 + (int)(gf() * 5), 6); }
    } else if (dom == B_DESERT) {
        bool sav = savanna_at(mx, mz);
        float x = x0 + 8 + gf() * (CHUNK - 16), z = z0 + 8 + gf() * (CHUNK - 16), d = road_dist(x, z, NULL);
        if (sav) {   // the savanna: zebra herds, giraffes, elephants and ostriches
            float r = gf();
            if (d > 14 && r < 0.3f) herd(c, P_ZEBRA, x, z, 3 + (int)(gf() * 8), 8 + gf() * 6);
            else if (d > 16 && r < 0.48f) herd(c, P_GIRAFFE, x, z, 1 + (int)(gf() * 4), 10);
            else if (d > 20 && r < 0.62f) herd(c, P_ELEPHANT, x, z, 1 + (int)(gf() * 5), 10);
            else if (d > 12 && r < 0.74f) herd(c, P_OSTRICH, x, z, 1 + (int)(gf() * 5), 8);
            giant_spawn(c, dom, x0, z0, true);
        } else {   // the desert: camels, big lizards and now and then ostriches
            float r = gf();
            if (d > 14 && r < 0.12f) herd(c, P_CAMEL, x, z, 1 + (int)(gf() * 5), 8);
            else if (d > 8 && r < 0.3f) life_add(c, P_LIZARD, x, z, gf() * 6.28f, 0.8f + gf() * 0.6f, -1);
            else if (d > 12 && r < 0.36f) herd(c, P_OSTRICH, x, z, 1 + (int)(gf() * 3), 6);
        }
        if (gf() < 0.12f) { float lx = x0 + gf() * CHUNK, lz = z0 + gf() * CHUNK; if (road_dist(lx, lz, NULL) > 7) life_add(c, P_LIZARD, lx, lz, gf() * 6.28f, 0.8f + gf() * 0.6f, -1); }
    } else if (dom == B_CITY || dom == B_BEACH) {   // dogs and big cats about the streets, yards and beach
        if (gf() < (dom == B_CITY ? 0.3f : 0.15f)) {
            RoadHit rh;
            if (road_dist(mx, mz, &rh) < 40) {
                float tx, tz; v3 p;
                road_point(rh.axis, rh.idx, (!(rh.axis & 1) ? mz : mx) + (gf() - 0.5f) * 50, &p, &tx, &tz);
                float o = (road_hw(rh.axis, rh.idx) + 3 + gf() * 6) * (gf() < 0.5f ? -1 : 1);
                bool cat = dom == B_CITY && gf() < 0.45f;
                life_add(c, cat ? P_CAT : P_DOG, p.x + tz * o, p.z - tx * o, gf() * 6.28f, cat ? 1.6f + gf() * 0.8f : 0.8f + gf() * 0.45f, -1);
            }
        }
    }
}
// Little families: here and there a grown animal has young ones by it, one or a whole litter depending on the kind, and sometimes the other parent.
// Made after everything else in the piece of land, from its own numbers, so nothing else moves.
static void family_spawn(Chunk *c) {
    static const uint8_t ODDS[P_ELEPHANT - P_COW + 1] = {16, 22, 16, 24, 42, 34, 34, 20, 26, 0, 34, 20, 20, 48, 18, 34, 42};   // in 100, for each grown one
    static const uint8_t MOST[P_ELEPHANT - P_COW + 1] = {2, 3, 1, 3, 7, 2, 5, 5, 5, 0, 7, 1, 1, 3, 1, 2, 2};
    int n = c->n;
    for (int i = 0; i < n; i++) {
        Obj o = c->o[i];
        if (!is_animal(o.type) || o.sc >= 3 || o.sc < (o.type == P_CAT ? 1.4f : 0.8f)) continue;
        uint32_t h = hash3(o.id, 40961u, wseed + 7);
        int k = o.type - P_COW;
        if ((int)(h % 100) >= ODDS[k]) continue;
        int most = MOST[k], kids = 1 + (most > 1 ? (int)((h >> 7) % 100 * (h >> 14 & 127) * most / 12700) : 0);   // small families more often
        bool both = !(h >> 21 & 3) && (o.type == P_BEAR || o.type == P_DEER || o.type == P_CAT || o.type == P_DOG || o.type == P_OSTRICH);   // herds have other grown ones already
        uint32_t keep = grng;
        for (int j = 0; j < kids + both; j++) {
            uint32_t q = hash3(h, (uint32_t)j, 77u);
            bool big = j == kids;
            float a = o.yaw + 1.2f + (q & 1023) / 1023.0f * 3.9f, r = (PT[o.type].crad * 1.5f + 0.5f) * o.sc + (big ? 1.2f : 0.3f) + (q >> 10 & 255) / 255.0f * 1.6f;
            float x = o.x + sinf(a) * r, z = o.z + cosf(a) * r, sc = big ? o.sc * (0.92f + (q >> 18 & 31) / 31.0f * 0.2f) : o.sc * (0.36f + (h >> 24 & 31) / 31.0f * 0.14f + (q >> 18 & 31) / 31.0f * 0.06f);
            if (road_dist(x, z, NULL) < 9) continue;
            add_free = true;
            life_add(c, o.type, x, z, o.yaw + ((q >> 23 & 255) / 255.0f - 0.5f) * 1.4f, sc, q % 4 ? o.var : -1);
            add_free = false;
        }
        grng = keep;
    }
}
// Prizes on some garage top decks and now and then on a flat roof, after the rest of the piece is made.
static void prize_spawn(Chunk *c) {
    int n = c->n;
    for (int i = 0; i < n; i++) {
        Obj *o = &c->o[i];
        float cy = cosf(o->yaw), sy = sinf(o->yaw), lx = 0, lz = 0, top = 0;
        if (o->type == P_GARAGE) { if (gf() > 0.32f) continue; lx = (gf() - 0.5f) * 16; lz = GA_RW * 0.5f + (gf() - 0.5f) * 6; top = o->y + GA_H * garage_n[o->var & 7]; }
        else if (o->type == P_BLDG && lib[o->type][o->var].roof > 0 && gf() < 0.03f) {
            const Model *md = &lib[o->type][o->var];
            float sx, s2; obj_stretch(o, &sx, &s2);
            lx = md->rox * o->sc * sx; lz = md->roz * o->sc * sx; top = o->y + md->roof * o->sc * s2;
        } else continue;
        float x = o->x + lx * cy + lz * sy, z = o->z - lx * sy + lz * cy;
        x = fminf(fmaxf(x, c->cx * CHUNK + 0.1f), c->cx * CHUNK + CHUNK - 0.1f);
        z = fminf(fmaxf(z, c->cz * CHUNK + 0.1f), c->cz * CHUNK + CHUNK - 0.1f);
        add_free = true;
        force_var = (int)(g32() % NPRIZE);
        Obj *p = chunk_add(c, P_PRIZE, x, z, gf() * 6.28f, 1, 0);
        force_var = -1; add_free = false;
        if (p) p->y = top;
    }
}

// Prizes on the ground in every kind of land: most a little way off a road where a driver can spot them, some far out in the open.
// Made last of all, so everything else in the piece stays as it was.
static void prize_ground(Chunk *c, float x0, float z0, float rd) {
    bool road = rd < 40;
    if (gf() > (road ? 0.075f : 0.03f)) return;
    for (int a = 0; a < 6; a++) {
        float x = x0 + 5 + gf() * (CHUNK - 10), z = z0 + 5 + gf() * (CHUNK - 10), d = road_dist(x, z, NULL);
        if (road ? d < 8 || d > 26 : d < 8) continue;
        float h = ground_h(x, z);
        if (h < 0.6f || deck_h(x, z) > -1e8f || fabsf(ground_h(x + 2, z) - h) > 1.2f || fabsf(ground_h(x, z + 2) - h) > 1.2f) continue;   // not in water, under a bridge or on a steep side
        force_var = (int)(g32() % NPRIZE);
        Obj *p = chunk_add(c, P_PRIZE, x, z, gf() * 6.28f, 1, 0);
        force_var = -1;
        if (p) return;
    }
}

// ---------- corvids: six kinds, each in four wing poses: folded, up, level, down
enum { BK_RAVEN, BK_ROOK, BK_JACKDAW, BK_MAGPIE, BK_JAY, BK_NUTCRACKER, BK_N };
static const float BK_SIZE[BK_N] = {1.5f, 1.15f, 0.85f, 1.0f, 0.85f, 0.9f};
static void build_birds(void) {
    for (int sp = 0; sp < BK_N; sp++) for (int pose = 0; pose < 4; pose++) {
        lib_begin();
        rgb_t K = C3(26, 26, 32), body = K, wing = K, belly = K, head = K, beak = C3(30, 30, 30);
        float tail = 0.2f;
        if (sp == BK_ROOK) beak = C3(170, 170, 176);
        if (sp == BK_JACKDAW) { body = wing = C3(50, 52, 58); head = C3(120, 124, 132); }
        if (sp == BK_MAGPIE) { belly = C3(240, 240, 236); wing = C3(30, 50, 70); tail = 0.42f; }
        if (sp == BK_JAY) { body = C3(70, 120, 210); wing = C3(60, 100, 200); belly = C3(230, 232, 236); head = C3(70, 120, 210); }
        if (sp == BK_NUTCRACKER) { body = belly = head = C3(150, 150, 154); wing = K; }
        if (sp == BK_RAVEN) tail = 0.28f;
        P(M_ICO, 0.18f, 0.17f, 0.42f, 0, 0, 0, body);
        PD(M_ICO, 0.15f, 0.1f, 0.3f, 0, -0.05f, 0.02f, belly);
        P(M_ICO, 0.13f, 0.13f, 0.14f, 0, 0.06f, 0.22f, head);
        if (sp == BK_JAY) PR(M_BOX, 0.03f, 0.1f, 0.06f, 0, 0.15f, 0.2f, 0, 0.6f, 0, head);
        P(M_BOX, 0.04f, 0.04f, 0.12f, 0, 0.05f, 0.33f, beak);
        PR(M_BOX, sp == BK_RAVEN ? 0.16f : 0.12f, 0.02f, tail, 0, 0.02f, -0.2f - tail * 0.5f, 0, -0.1f, 0, wing);
        if (pose == 0) for (int s = -1; s <= 1; s += 2) PR(M_BOX, 0.03f, 0.09f, 0.32f, s * 0.09f, 0.02f, -0.05f, 0, 0, 0, wing);
        else {
            float rl = pose == 1 ? 0.7f : pose == 2 ? 0 : -0.5f;
            for (int s = -1; s <= 1; s += 2) {
                float c = cosf(rl), sn = sinf(rl);
                PR(M_BOX, 0.46f, 0.02f, 0.2f, s * (0.08f + 0.23f * c), 0.23f * sn, 0, 0, 0, s * rl, wing);
                if (sp == BK_MAGPIE) PD(M_BOX, 0.16f, 0.025f, 0.14f, s * (0.08f + 0.36f * c), 0.36f * sn, 0, 0 ? K : C3(240, 240, 236));
            }
        }
        lib_end(P_BIRD);
    }
}

// ---------- stores: 8 zones of 4 each, the walls and roof in the zone's own style, a neon sign in the zone's color in one of six shapes, bulbs along the front
static float sg_yaw, sg_x, sg_y, sg_z;   // where the sign being drawn stands and the way it faces
static void sg_seg(float u1, float v1, float u2, float v2, float th, rgb_t col) {   // one neon tube on the sign, from one point to another on its face
    float du = u2 - u1, dv = v2 - v1, L = sqrtf(du * du + dv * dv), um = (u1 + u2) * 0.5f, vm = (v1 + v2) * 0.5f;
    MPart *p = PR(M_BOX, L + th * 0.6f, th, th, sg_x + cosf(sg_yaw) * um, sg_y + vm, sg_z - sinf(sg_yaw) * um, sg_yaw, 0, atan2f(-dv, du), col);
    p->f |= PF_GLOW;
}
static void sg_ring(int n, float ru, float rv, float a0, float th, rgb_t col) {
    for (int i = 0; i < n; i++) { float a = a0 + 6.2832f * i / n, b = a0 + 6.2832f * (i + 1) / n; sg_seg(cosf(a) * ru, sinf(a) * rv, cosf(b) * ru, sinf(b) * rv, th, col); }
}
static void sg_ring_at(float cu, float cv, int n, float ru, float rv, float a0, float th, rgb_t col) {
    for (int i = 0; i < n; i++) { float a = a0 + 6.2832f * i / n, b = a0 + 6.2832f * (i + 1) / n; sg_seg(cu + cosf(a) * ru, cv + sinf(a) * rv, cu + cosf(b) * ru, cv + sinf(b) * rv, th, col); }
}
static void sg_rect(float fx, float fy, float cut, float th, rgb_t col) {   // a tube round the board's edge, its corners cut by cut
    sg_seg(-fx + cut, fy, fx - cut, fy, th, col); sg_seg(-fx + cut, -fy, fx - cut, -fy, th, col);
    sg_seg(-fx, fy - cut, -fx, -fy + cut, th, col); sg_seg(fx, fy - cut, fx, -fy + cut, th, col);
    if (cut > 0) { sg_seg(-fx, fy - cut, -fx + cut, fy, th, col); sg_seg(fx - cut, fy, fx, fy - cut, th, col); sg_seg(-fx, -fy + cut, -fx + cut, -fy, th, col); sg_seg(fx - cut, -fy, fx, -fy + cut, th, col); }
}
// Upscale buildings: glass towers, stepped towers with a crown, twin slabs joined high up, and low glass fronted shops
// with a garden on the roof. Run-down buildings: brick walk-ups with a fire escape and boarded windows, warehouses with
// a sawtooth roof, corner shops with a faded awning and a shutter, and narrow row houses with front steps.
static const rgb_t UP_C[6] = {C3(232, 228, 216), C3(214, 204, 178), C3(190, 196, 204), C3(244, 240, 232), C3(176, 182, 190), C3(222, 206, 160)};
static const rgb_t UP_GL[4] = {C3(70, 120, 170), C3(60, 150, 160), C3(110, 140, 180), C3(46, 80, 120)};
static const rgb_t RUN_C[6] = {C3(134, 74, 58), C3(118, 96, 80), C3(112, 116, 108), C3(150, 112, 84), C3(98, 110, 116), C3(140, 128, 104)};
static const rgb_t GOLD_T = C3(214, 176, 90), BOARD_C = C3(132, 100, 64), RUST_C = C3(120, 70, 44);
static void build_district_bldgs(void) {
    for (int v = 0; v < NVAR / 2; v++) {   // upscale
        lib_begin();
        int st = v % 4;
        rgb_t c = UP_C[irange(0, 5)], gl = UP_GL[irange(0, 3)];
        if (st == 0) {   // glass tower: all glass, thin frames up the sides, a lit crown
            float w = frange(12, 18), d = frange(12, 18), h = frange(44, 72);
            P(M_BOX, w, h, d, 0, h * 0.5f, 0, cscale(gl, 0.8f));
            int nb = 9;
            for (int i = 0; i < nb; i++) fwin(w + 0.12f, h / nb * 0.62f, d + 0.12f, 0, 3 + i * (h - 4) / nb + h / nb * 0.3f, 0, gl);
            for (int i = 0; i < 4; i++) { float fx = (i & 1 ? 0.5f : -0.5f) * w, fz = (i & 2 ? 0.5f : -0.5f) * d; PD(M_BOX, 0.5f, h, 0.5f, fx, h * 0.5f, fz, c); }
            P(M_BOX, w * 0.8f, 2.5f, d * 0.8f, 0, h + 1.25f, 0, c);
            PD(M_BOX, w * 0.82f, 0.4f, d * 0.82f, 0, h + 2.3f, 0, C3(150, 220, 255))->f |= PF_GLOW;
            P(M_BOX, w + 2, 4, d + 2, 0, 2, 0, c);    // the lobby
            fwin(w + 2.1f, 2.6f, d + 2.1f, 0, 1.9f, 0, gl);
        } else if (st == 1) {   // stepped tower with gold trim, a crown and a spire
            float w = frange(16, 22), d = frange(16, 22), y = 0;
            int ns = irange(3, 4);
            for (int i = 0; i < ns; i++) {
                float k = 1 - i * 0.2f, sh = i == 0 ? frange(18, 26) : frange(8, 14);
                P(M_BOX, w * k, sh, d * k, 0, y + sh * 0.5f, 0, c);
                facade(w * k, sh, d * k, 0, y, 0, c, gl, 2);
                PD(M_BOX, w * k + 0.3f, 0.5f, d * k + 0.3f, 0, y + sh - 0.25f, 0, GOLD_T);
                y += sh;
            }
            float k = 1 - ns * 0.2f;
            if (k < 0.25f) k = 0.25f;
            P(M_PYR, w * k, 6, d * k, 0, y + 3, 0, GOLD_T);
            PD(M_CYL6, 0.25f, 10, 0.25f, 0, y + 9, 0, C3(200, 200, 206));
            PD(M_BOX, 0.5f, 0.5f, 0.5f, 0, y + 14, 0, C3(255, 70, 60))->f |= PF_GLOW;
        } else if (st == 2) {   // two slim slabs with a glass bridge between them high up
            float w = frange(9, 12), d = frange(12, 16), gap = frange(6, 10), h = frange(40, 60), h2 = h * frange(0.75f, 0.95f);
            for (int s = -1; s <= 1; s += 2) {
                float hh = s < 0 ? h : h2, x = s * (gap + w) * 0.5f;
                P(M_BOX, w, hh, d, x, hh * 0.5f, 0, c);
                facade(w, hh, d, x, 0, 0, c, gl, 1);
            }
            float by = h2 * 0.7f;
            P(M_BOX, gap + 0.4f, 4, d * 0.5f, 0, by, 0, cscale(gl, 0.9f));
            fwin(gap + 0.5f, 2.6f, d * 0.5f + 0.1f, 0, by, 0, gl);
            P(M_BOX, gap + w * 2 + 2, 3.5f, d + 2, 0, 1.75f, 0, c);
        } else {   // low shop with big windows, awnings and a garden on the roof
            float w = frange(14, 20), d = frange(12, 16), h = frange(7, 10);
            P(M_BOX, w, h, d, 0, h * 0.5f, 0, c);
            fwin(w + 0.12f, 3.2f, d + 0.12f, 0, 2.1f, 0, gl);
            fwin(w + 0.12f, 1.6f, d + 0.12f, 0, h - 2.2f, 0, gl);
            rgb_t aw = frand() < 0.5f ? C3(40, 70, 60) : C3(30, 40, 70);
            PD(M_BOX, w * 0.9f, 0.2f, 1.8f, 0, 4.0f, d * 0.5f + 0.9f, aw)->role = 3;
            P(M_BOX, w * 0.9f, 0.6f, d * 0.9f, 0, h + 0.3f, 0, C3(80, 140, 70));
            for (int i = 0; i < 3; i++) { float tx = (i - 1) * w * 0.28f; PD(M_CYL6, 0.15f, 1.6f, 0.15f, tx, h + 1.4f, d * 0.15f, C3(100, 76, 50)); PD(M_ICO, 1.4f, 1.3f, 1.4f, tx, h + 2.6f, d * 0.15f, C3(70, 150, 70)); }
            PD(M_BOX, w * 0.94f, 1, 0.2f, 0, h + 0.5f, d * 0.47f, C3(200, 210, 220));   // a glass rail
        }
        lib_end(P_BLDG);
    }
    for (int v = 0; v < NVAR / 2; v++) {   // run-down
        lib_begin();
        int st = v % 4;
        rgb_t c = RUN_C[irange(0, 5)], gl = C3(52, 58, 60);
        if (st == 0) {   // brick walk-up with a fire escape on the front and some windows boarded up
            float w = frange(10, 14), d = frange(10, 14), fh = 3.2f;
            int nf = irange(3, 5);
            float h = nf * fh + 1;
            P(M_BOX, w, h, d, 0, h * 0.5f, 0, c);
            PD(M_BOX, w + 0.3f, 0.6f, d + 0.3f, 0, h - 0.3f, 0, cscale(c, 0.8f));   // a cornice
            for (int f = 0; f < nf; f++) for (int i = 0; i < 3; i++) {
                float wx = (i - 1) * w * 0.3f, wy = 2 + f * fh;
                bool board = frand() < 0.3f;
                PD(M_BOX, 1.3f, 1.7f, 0.12f, wx, wy, d * 0.5f + 0.04f, board ? BOARD_C : gl)->f |= board ? 0 : PF_WIN;
                if (board) PD(M_BOX, 1.5f, 0.25f, 0.18f, wx, wy + 0.3f, d * 0.5f + 0.08f, cscale(BOARD_C, 0.8f));
            }
            for (int f = 1; f < nf; f++) {   // landings and the ladder between them
                float y = f * fh;
                PD(M_BOX, w * 0.45f, 0.15f, 1.2f, w * 0.18f, y, d * 0.5f + 0.6f, C3(40, 40, 42));
                PD(M_BOX, w * 0.45f, 0.9f, 0.08f, w * 0.18f, y + 0.5f, d * 0.5f + 1.2f, C3(40, 40, 42));
                PR(M_BOX, 0.6f, 0.1f, fh * 1.25f, w * 0.18f + (f & 1 ? 1 : -1) * w * 0.12f, y + fh * 0.5f, d * 0.5f + 0.6f, 0, 0.9f, 0, C3(40, 40, 42));
            }
            PD(M_CYL8, 1.6f, 2.4f, 1.6f, w * 0.25f, h + 2.4f, -d * 0.2f, cscale(BOARD_C, 0.9f));   // a water tank on legs
            for (int l = 0; l < 4; l++) PD(M_BOX, 0.15f, 1.2f, 0.15f, w * 0.25f + (l & 1 ? 0.9f : -0.9f), h + 0.6f, -d * 0.2f + (l & 2 ? 0.9f : -0.9f), C3(60, 50, 40));
            P(M_BOX, 1.6f, 2.4f, 0.3f, -w * 0.3f, 1.2f, d * 0.5f + 0.1f, C3(60, 46, 36))->role = 3 | RL_DARK;
        } else if (st == 1) {   // old warehouse: a sawtooth roof, a roll-up door and a row of dark high windows
            float w = frange(18, 26), d = frange(14, 20), h = frange(6, 8);
            P(M_BOX, w, h, d, 0, h * 0.5f, 0, c);
            int nt = irange(3, 5);
            for (int i = 0; i < nt; i++) { float tx = (i + 0.5f) / nt * w - w * 0.5f; PR(M_BOX, w / nt, 0.3f, d * 0.98f, tx, h + 1.1f, 0, 0, 0, 0.55f, cscale(c, 0.8f));  PD(M_BOX, 0.2f, 2.0f, d * 0.98f, tx + w / nt * 0.45f, h + 1, 0, gl); }
            PD(M_BOX, 5, 4.2f, 0.15f, -w * 0.15f, 2.1f, d * 0.5f + 0.05f, C3(150, 146, 136));
            for (int i = 0; i < 6; i++) PD(M_BOX, 5, 0.06f, 0.2f, -w * 0.15f, 0.4f + i * 0.7f, d * 0.5f + 0.1f, C3(110, 106, 98));
            fwin(w + 0.1f, 0.9f, d + 0.1f, 0, h - 1.3f, 0, gl);
            PD(M_BOX, w * 0.3f, 1.2f, 0.12f, w * 0.25f, h - 2.6f, d * 0.5f + 0.05f, RUST_C);   // an old faded sign
        } else if (st == 2) {   // corner shop: faded striped awning, a shutter half down, flat roof with old junk
            float w = frange(10, 14), d = frange(10, 13), h = frange(7, 9);
            P(M_BOX, w, h, d, 0, h * 0.5f, 0, c);
            PD(M_BOX, w * 0.8f, 2.6f, 0.12f, 0, 1.9f, d * 0.5f + 0.04f, gl)->f |= PF_WIN;
            PD(M_BOX, w * 0.8f, 1.4f, 0.18f, 0, 2.6f, d * 0.5f + 0.1f, C3(140, 140, 136));   // the shutter
            rgb_t a1 = cmix(C3(190, 60, 50), C3(150, 140, 130), 0.5f), a2 = C3(200, 190, 170);
            for (int i = 0; i < 6; i++) PR(M_BOX, w * 0.85f / 6, 0.12f, 1.8f, (i + 0.5f) / 6 * w * 0.85f - w * 0.425f, 3.9f, d * 0.5f + 0.8f, 0, -0.35f, 0, i & 1 ? a1 : a2);
            PD(M_BOX, w * 0.5f, 0.9f, 0.2f, 0, 5.0f, d * 0.5f + 0.1f, cscale(C3(60, 120, 150), 0.7f));
            fwin(w + 0.1f, 1.4f, d + 0.1f, 0, h - 2, 0, gl);
            PD(M_BOX, 1.4f, 1, 1.4f, -w * 0.25f, h + 0.5f, 0, C3(150, 150, 150));   // an old cooling box
            PD(M_CYL6, 0.2f, 2.5f, 0.2f, w * 0.3f, h + 1.25f, -d * 0.2f, C3(120, 120, 124));
        } else {   // narrow row houses, two to three joined, front steps
            int nh = irange(2, 3);
            float hw = frange(5, 6.5f), d = frange(10, 12);
            for (int i = 0; i < nh; i++) {
                float x = (i - (nh - 1) * 0.5f) * hw, h = frange(7, 10);
                rgb_t ci = RUN_C[(i * 2 + v) % 6];
                P(M_BOX, hw - 0.1f, h, d, x, h * 0.5f, 0, ci);
                PD(M_BOX, hw, 0.5f, d + 0.2f, x, h + 0.25f, 0, cscale(ci, 0.75f));
                for (int f = 0; f < 2; f++) { bool board = frand() < 0.25f; PD(M_BOX, 1.2f, 1.6f, 0.12f, x + hw * 0.18f, 2.4f + f * 3.2f, d * 0.5f + 0.04f, board ? BOARD_C : gl)->f |= board ? 0 : PF_WIN; }
                P(M_BOX, 1.2f, 2.3f, 0.2f, x - hw * 0.2f, 1.85f, d * 0.5f + 0.08f, C3(70, 50, 40))->role = 3 | RL_DARK;
                for (int s = 0; s < 3; s++) PD(M_BOX, 1.6f, 0.25f, 0.5f, x - hw * 0.2f, 0.125f + s * 0.25f, d * 0.5f + 1.2f - s * 0.4f, C3(150, 146, 140));
            }
        }
        lib_end(P_BLDG);
    }
}
// a fountain for a plaza, a planter with a hedge or flowers, and a dumpster with its lid up or down
static void build_street_things(void) {
    for (int v = 0; v < 4; v++) {
        lib_begin();
        rgb_t stone = v & 1 ? C3(214, 208, 196) : C3(186, 190, 196), water = C3(80, 170, 220);
        P(M_CYL12, 5.2f, 0.9f, 5.2f, 0, 0.45f, 0, stone);
        PD(M_CYL12, 4.8f, 0.1f, 4.8f, 0, 0.82f, 0, water)->f |= PF_GLOW;
        P(M_CYL8, 0.6f, 2.0f, 0.6f, 0, 1.4f, 0, stone);
        P(M_CYL12, 2.0f, 0.4f, 2.0f, 0, 2.4f, 0, stone);
        if (v >= 2) { P(M_CYL8, 0.4f, 1.0f, 0.4f, 0, 3.0f, 0, stone); P(M_CYL8, 1.0f, 0.3f, 1.0f, 0, 3.5f, 0, stone); }
        PD(M_ICO, 0.5f, v >= 2 ? 1.4f : 1.0f, 0.5f, 0, v >= 2 ? 4.2f : 3.1f, 0, C3(190, 230, 255))->f |= PF_GLOW;
        lib_end(P_FOUNTAIN);
    }
    for (int v = 0; v < 4; v++) {
        lib_begin();
        P(M_BOX, 1.6f, 0.6f, 0.9f, 0, 0.3f, 0, v & 1 ? C3(120, 120, 124) : C3(150, 110, 80));
        if (v < 2) P(M_BOX, 1.5f, 0.6f, 0.8f, 0, 0.85f, 0, C3(60, 130, 60));
        else { static const rgb_t FL[3] = {C3(230, 80, 120), C3(250, 210, 60), C3(170, 110, 230)}; for (int i = 0; i < 5; i++) PD(M_ICO, 0.35f, 0.3f, 0.35f, -0.6f + i * 0.3f, 0.75f, (i & 1) ? 0.15f : -0.15f, FL[(i + v) % 3]); P(M_BOX, 1.5f, 0.15f, 0.8f, 0, 0.62f, 0, C3(70, 120, 60)); }
        lib_end(P_PLANTER);
    }
    for (int v = 0; v < 4; v++) {
        lib_begin();
        rgb_t c = v & 1 ? C3(50, 110, 70) : C3(50, 80, 130);
        P(M_BOX, 2.2f, 1.3f, 1.4f, 0, 0.8f, 0, c);
        if (v < 2) PR(M_BOX, 2.2f, 0.1f, 1.4f, 0, 1.5f, -0.25f, 0, 0.5f, 0, cscale(c, 0.8f)); else P(M_BOX, 2.25f, 0.1f, 1.45f, 0, 1.5f, 0, cscale(c, 0.8f));
        for (int i = 0; i < 4; i++) PD(M_CYL6, 0.12f, 0.15f, 0.12f, (i & 1 ? 0.9f : -0.9f), 0.08f, (i & 2 ? 0.55f : -0.55f), C3(30, 30, 30));
        lib_end(P_DUMPSTER);
    }
}
// a traffic light: a pole on the corner, an arm out over the lanes, and a head of three lamps facing the cars coming in
static const rgb_t TL_R = C3(255, 40, 30), TL_Y = C3(255, 190, 20), TL_G = C3(40, 255, 110), TL_OFF = C3(40, 40, 36);
// The big green road sign over a main road: a post each side, a beam, and the board. var: 0 and 1 a plain road, 2 and 3 a highway, odd ones on east to west roads.
static void build_gantries(void) {
    for (int v = 0; v < 4; v++) {
        lib_begin();
        float hw = v >= 2 ? 8.2f : 4.4f, span = 2 * (hw + 1.4f), mid = -span * 0.5f, bw = fminf(12, span - 2.0f), bh = bw / 4;
        rgb_t steel = C3(150, 154, 160), green = C3(0, 104, 62);
        P(M_BOX, 0.4f, 7.4f, 0.4f, 0, 3.7f, 0, steel);
        P(M_BOX, 0.4f, 7.4f, 0.4f, -span, 3.7f, 0, steel);
        P(M_BOX, span, 0.3f, 0.3f, mid, 7.1f, -0.25f, steel);
        P(M_BOX, span, 0.2f, 0.2f, mid, 6.2f, -0.25f, steel);
        P(M_BOX, bw, bh, 0.14f, mid, 6.4f + bh * 0.5f, 0, green);
        lib_photo(mid, 6.4f + bh * 0.5f, 0.09f, bw * 0.5f - 0.05f, bh * 0.5f - 0.05f, 0);
        lib_end(P_GANTRY);
    }
}
static void build_tlights(void) {
    for (int v = 0; v < 2; v++) {
        lib_begin();
        rgb_t pole = C3(70, 74, 80), head = C3(36, 38, 30);
        float arm = v == 0 ? 6.5f : 3.6f;   // over a highway's two lanes, or a plain road's one
        P(M_CYL8, 0.26f, 5.6f, 0.26f, 0, 2.8f, 0, pole);
        P(M_BOX, arm, 0.16f, 0.16f, -arm * 0.5f, 5.4f, 0, pole);
        for (int h = 0; h < 2; h++) {   // one head over the lanes, one low on the pole
            float hx = h == 0 ? -arm + 0.5f : 0, hy = h == 0 ? 4.7f : 2.9f;
            P(M_BOX, 0.5f, 1.4f, 0.4f, hx, hy, -0.05f, head);
            for (int l = 0; l < 3; l++) P(M_BOX, 0.3f, 0.3f, 0.06f, hx, hy + 0.42f - l * 0.42f, -0.27f, l == 0 ? TL_R : l == 1 ? TL_Y : TL_G)->f |= PF_GLOW;
        }
        lib_end(P_TLIGHT);
    }
    {   // var 2: a stop sign, a red octagon with a white rim on a post, facing the cars coming in
        lib_begin();
        P(M_CYL8, 0.08f, 2.5f, 0.08f, 0, 1.25f, 0.06f, C3(150, 154, 160));
        PR(M_CYL8, 0.84f, 0.04f, 0.84f, 0, 2.45f, 0, PI_F / 8, PI_F / 2, 0, C3(245, 245, 240));
        PR(M_CYL8, 0.74f, 0.05f, 0.74f, 0, 2.45f, -0.02f, PI_F / 8, PI_F / 2, 0, C3(200, 22, 28));
        P(M_BOX, 0.46f, 0.11f, 0.02f, 0, 2.45f, -0.055f, C3(245, 245, 240));   // the word, as a white band
        lib_end(P_TLIGHT);
    }
}
static void build_stores(void) {
    for (int zn = 0; zn < ZN_N; zn++) for (int v = 0; v < 4; v++) {
        lib_begin();
        rgb_t nc = ZONE_COL[zn], white = C3(250, 246, 236), dark = C3(34, 34, 40), glass = C3(60, 80, 100);
        float w = frange(12, 15), d = frange(9, 11), h = frange(4.4f, 5.4f), top = h;
        bool gable = zn == ZN_MOUNT || zn == ZN_FARM || zn == ZN_PINE || zn == ZN_AUTUMN;
        static const rgb_t WALL[ZN_N] = {C3(74, 78, 90), C3(120, 82, 52), C3(240, 200, 210), C3(172, 42, 38), C3(214, 172, 122), C3(112, 72, 42), C3(238, 224, 192), C3(204, 164, 104)};
        static const rgb_t ROOF[ZN_N] = {C3(50, 52, 58), C3(70, 74, 80), C3(240, 240, 236), C3(120, 124, 130), C3(190, 150, 104), C3(52, 92, 54), C3(168, 62, 42), C3(196, 166, 86)};
        rgb_t wc = WALL[zn];
        if (zn == ZN_BEACH) { static const rgb_t BC[3] = {C3(240, 200, 210), C3(190, 230, 246), C3(250, 236, 180)}; wc = BC[v % 3]; }
        if (zn == ZN_SAVANNA) {   // a round hut with a tall grass roof
            float r = w * 0.5f;
            P(M_CYL8, w, h, w, 0, h * 0.5f, 0, wc);
            P(M_CONE6, w * 1.35f, h * 1.1f, w * 1.35f, 0, h + h * 0.55f, 0, ROOF[zn]);
            top = h * 2.1f; d = w;
            (void)r;
        } else {
            P(M_BOX, w, h, d, 0, h * 0.5f, 0, wc);
            if (gable) {
                float a = zn == ZN_MOUNT || zn == ZN_PINE ? 0.62f : 0.48f, half = w * 0.5f + 0.5f, sl = half / cosf(a);
                for (int s = -1; s <= 1; s += 2) PR(M_BOX, sl, 0.28f, d + 0.8f, s * half * 0.5f, h + tanf(a) * half * 0.5f, 0, 0, 0, s * a, ROOF[zn]);
                P(M_WEDGE, w * 0.98f, tanf(a) * w * 0.5f, 0.2f, 0, h + tanf(a) * w * 0.25f, d * 0.5f - 0.1f, wc);   // the gable end
                top = h + tanf(a) * half;
                if (zn == ZN_MOUNT || zn == ZN_PINE) P(M_BOX, 1.0f, top - h + 1.6f, 1.0f, w * 0.3f, h + (top - h + 1.6f) * 0.5f, -d * 0.2f, C3(130, 128, 124));   // a stone chimney
            } else {
                P(M_BOX, w + 0.3f, 0.6f, d + 0.3f, 0, h + 0.3f, 0, ROOF[zn]);   // a flat roof with a lip
                top = h + 0.6f;
                if (zn == ZN_DESERT) for (int i = -2; i <= 2; i++) P(M_BOX, 0.3f, 0.3f, 1.2f, i * w * 0.2f, h - 0.4f, d * 0.5f + 0.5f, C3(110, 72, 42));   // log ends poking out
            }
            // the shop front: a door, big windows, an awning
            PD(M_BOX, 1.7f, 2.5f, 0.1f, 0, 1.25f, d * 0.5f + 0.05f, dark);
            for (int s = -1; s <= 1; s += 2) PD(M_BOX, w * 0.3f, 1.7f, 0.1f, s * w * 0.27f, 1.9f, d * 0.5f + 0.05f, glass)->f |= PF_WIN;
            int na = 8;
            for (int i = 0; i < na; i++) {   // striped awning
                rgb_t ac = (i & 1) ? white : (zn == ZN_CITY || zn == ZN_BEACH ? nc : cscale(wc, 0.7f));
                PR(M_BOX, w / na, 0.08f, 1.6f, -w * 0.5f + (i + 0.5f) * w / na, 3.15f, d * 0.5f + 0.7f, 0, -0.35f, 0, ac);
            }
        }
        // a neon line and bulbs along the front edge
        float fz = d * 0.5f + 0.08f;
        if (zn != ZN_SAVANNA) {
            MPart *t = P(M_BOX, w, 0.14f, 0.1f, 0, h - 0.15f, fz, nc); t->f |= PF_GLOW;
            for (int i = 0; i < 12; i++) { MPart *b = PD(M_ICO, 0.22f, 0.22f, 0.22f, -w * 0.48f + i * w * 0.96f / 11, h - 0.5f, fz + 0.05f, (i & 1) ? C3(255, 230, 160) : white); b->f |= PF_GLOW; }
        } else {
            for (int i = 0; i < 12; i++) { float a = 6.2832f * i / 12; MPart *b = PD(M_ICO, 0.24f, 0.24f, 0.24f, sinf(a) * w * 0.53f, h + 0.15f, cosf(a) * w * 0.53f, (i & 1) ? C3(255, 230, 160) : nc); b->f |= PF_GLOW; }
        }
        // the sign: on the roof, or high on a pole by the road turned to face the drivers
        int shape = (zn * 3 + v * 5) % 6;
        float R = frange(2.0f, 2.7f);
        bool pylon = (v & 1) || zn == ZN_SAVANNA;
        if (pylon) {
            float px = w * 0.5f + 2.5f, pz = d * 0.5f + 4, ph = top + 3;
            P(M_BOX, 0.35f, ph, 0.35f, px, ph * 0.5f, pz, C3(120, 122, 128));
            sg_yaw = PI_F / 2; sg_x = px; sg_y = ph + R; sg_z = pz;
        } else {
            sg_yaw = 0; sg_x = 0; sg_y = top + R + 0.7f; sg_z = gable ? 0 : d * 0.3f;
            for (int s = -1; s <= 1; s += 2) P(M_BOX, 0.2f, R + 0.9f, 0.2f, s * R * 0.7f, top + (R + 0.9f) * 0.5f - 0.2f, sg_z, C3(90, 92, 98));
        }
        float bw = shape == 0 ? R * 3.4f : R * 2.4f, bh = shape == 0 ? R * 2.2f : R * 2.4f;
        PR(M_BOX, bw, bh, 0.12f, sg_x, sg_y, sg_z, sg_yaw, 0, 0, dark);   // the board behind the tubes
        // A neon tube frames the board and the name fills the inside, like a real store sign. Each shape adds its own touch round the frame
        float th = 0.16f, fx = bw * 0.5f - 0.15f, fy = bh * 0.5f - 0.15f, in = 0.24f;
        switch (shape) {
        case 0: sg_rect(fx, fy, 0, th, nc); break;
        case 1: sg_rect(fx, fy, 0, th, nc); sg_rect(fx - 0.26f, fy - 0.26f, 0, th * 0.7f, nc); in = 0.48f; break;   // a double line
        case 2: sg_rect(fx, fy, 0, th, nc); for (int i = 0; i < 10; i++) { float a = 1.5708f + 6.2832f * i / 10, b = 1.5708f + 6.2832f * (i + 1) / 10, ra = i & 1 ? 0.25f : 0.55f, rb = i & 1 ? 0.55f : 0.25f; sg_seg(cosf(a) * ra, fy + 0.6f + sinf(a) * ra, cosf(b) * rb, fy + 0.6f + sinf(b) * rb, th, nc); } break;   // a star on top
        case 3: sg_rect(fx, fy, 0, th, nc); sg_ring_at(-fx - 0.55f, 0, 4, 0.45f, 0.6f, 0, th, nc); sg_ring_at(fx + 0.55f, 0, 4, 0.45f, 0.6f, 0, th, nc); break;   // diamonds at the ends
        case 4: sg_rect(fx, fy, 0, th, nc); sg_seg(0, -fy - 0.2f, 0, -fy - 1.4f, th, nc); sg_seg(-0.5f, -fy - 0.9f, 0, -fy - 1.4f, th, nc); sg_seg(0.5f, -fy - 0.9f, 0, -fy - 1.4f, th, nc); break;   // an arrow down at the door
        default: sg_rect(fx, fy, 0.5f, th, nc); in = 0.34f; break;   // cut corners
        }
        {   // the store's name filling the board inside the frame, both sides
            float hw2 = fx - in, hh2 = fy - in, nx = sinf(sg_yaw), nz = cosf(sg_yaw);
            lib_photo(sg_x + nx * 0.1f, sg_y, sg_z + nz * 0.1f, hw2, hh2, sg_yaw);
            lib_photo(sg_x - nx * 0.1f, sg_y, sg_z - nz * 0.1f, hw2, hh2, sg_yaw + PI_F);
        }
        lib_end(P_STORE);
    }
}
