#include "world/world.hpp"

#include "world/landmarks.hpp"

#include <algorithm>
#include <array>
#include <queue>
#include <thread>
float hash2(int x, int z) {
    unsigned h = unsigned(x) * 374761393u + unsigned(z) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xffff) / 65535.f;
}
float vnoise(float x, float z) {
    const float fx = std::floor(x), fz = std::floor(z);
    const int ix = int(fx), iz = int(fz);
    float u = x - fx, v = z - fz;
    u = u * u * (3 - 2 * u);
    v = v * v * (3 - 2 * v);
    return mix(mix(hash2(ix, iz), hash2(ix + 1, iz), u), mix(hash2(ix, iz + 1), hash2(ix + 1, iz + 1), u), v);
}
namespace {
float hills(float x, float z) {
    return 60 * (vnoise(x / 420 + 7, z / 420 + 3) - .35f) + 16 * (vnoise(x / 110, z / 110) - .5f) +
           2.2f * (vnoise(x / 24, z / 24) - .5f);
}
float cityAt(float x, float z) {
    return smooth(1180, 860, std::max(std::fabs(x), std::fabs(z)));
}
float coastTown(float x, float z) {
    return smooth(760, 480, std::hypot(x - 3900, z - 900));
}
float riftLine(float z) {
    return -2560 + 260 * (vnoise(z / 700 + 20, 4) - .5f);
}
float saltAt(float x, float z) {
    return smooth(1050, 760, std::hypot((x + 4700) * .85f, z - 1500));
}
float shore(float z) {
    return 4330 + 340 * (vnoise(z / 900 + 50, 9) - .5f);
}
} // namespace
float baseLand(float x, float z) {
    const float high = smooth(-1250, -3000, z) * smooth(-3100, -1900, x) * smooth(3600, 2100, x),
                roll = .35f + .65f * high;
    float h = 34 + 95 * smooth(-900, -2200, x) + 205 * high +
              hills(x, z) * roll * (1 - .92f * cityAt(x, z)) * (1 - .9f * coastTown(x, z));
    h -= 24 * smooth(900, 3800, x);
    h += 70 * smooth(1500, 3400, z) * smooth(3500, 1500, x) * (vnoise(x / 600, z / 600 + 40)); // the southern ridges
    const float rift = smooth(riftLine(z), riftLine(z) - 430, x);
    if (rift > 0) {
        const float dune =
            9 * std::pow(vnoise(x / 95 + 3, z / 210), 2.f) + 26 * smooth(.62f, .9f, vnoise(x / 520 + 9, z / 520));
        const float f = mix(9 + dune + 5 * (vnoise(x / 60, z / 60) - .5f), 5.5f, saltAt(x, z));
        h = mix(h, f, rift);
    }
    h += 380 * std::pow(smooth(1500, 150, std::hypot(x + 3900, z + 4700)), 1.6f); // the old volcano, north-west
    const float sea = smooth(shore(z) - 90, shore(z) + 260, x);
    return mix(h, -14, sea);
}
float World::forest(float x, float z) const {
    const float high = biome(x, z).z;
    return high < .05f ? 0 : smooth(.45f, .8f, high) * smooth(.40f, .47f, vnoise(x / 330 + 21, z / 330 + 4));
}
V3 World::biome(float x, float z) const {
    return {cityAt(x, z),
            smooth(riftLine(z) - 120, riftLine(z) - 420, x) *
                (1 - smooth(1700, 900, std::hypot(x + 3900, z + 4700)) * .5f),
            smooth(-1500, -2700, z) * smooth(-3000, -2200, x) * smooth(3300, 2300, x)};
}
const char* World::placeName(float x, float z) const {
    if (cityAt(x, z) > .4f)
        return x < -300 && z > 200                        ? "Gikomba"
               : x > 250 && z < -100                      ? "Upper Hill"
               : std::fabs(x) < 330 && std::fabs(z) < 330 ? "Downtown Jiji"
                                                          : "Jiji";
    if (coastTown(x, z) > .4f)
        return "Mji Mkongwe";
    if (saltAt(x, z) > .4f)
        return "Chumvi Salt Pan";
    const V3 b = biome(x, z);
    if (std::hypot(x + 3900, z + 4700) < 1500)
        return "Mlima Moto";
    if (b.y > .5f)
        return "Jangwa";
    if (x < -1700)
        return "The Escarpment";
    if (forest(x, z) > .5f)
        return "Msitu wa Mawingu"; // the forest of clouds
    if (b.z > .4f)
        return "Majani Highlands";
    if (x > 3300)
        return "The Coast";
    if (z > 1500)
        return "Nyanda Plains";
    return "Jiji Outskirts";
}
void World::addRoad(std::string name, RoadKind k, std::vector<V3> c, bool loop, bool keep, int passes) {
    Road r;
    r.name = std::move(name);
    r.kind = k;
    r.loop = loop;
    r.half = k == RoadKind::Avenue    ? 8.2f
             : k == RoadKind::Street  ? 5.2f
             : k == RoadKind::Highway ? 5.6f
             : k == RoadKind::Track   ? 3.4f
                                      : 4.6f;
    const int n = int(c.size()), seg = loop ? n : n - 1;
    std::vector<V3> fine;
    auto C = [&](int i) {
        return loop     ? c[size_t((i + n) % n)]
               : i < 0  ? c[0] * 2 - c[1]
               : i >= n ? c[size_t(n - 1)] * 2 - c[size_t(n - 2)]
                        : c[size_t(i)];
    };
    for (int i = 0; i < seg; ++i) {
        const V3 a = C(i - 1), b = C(i), d = C(i + 1), e = C(i + 2);
        const int m = std::max(8, int(len(V3{d.x - b.x, 0, d.z - b.z}) / 1.5f));
        for (int q = 0; q < m; ++q) {
            const float t = float(q) / float(m), t2 = t * t, t3 = t2 * t;
            fine.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) *
                           .5f);
        }
    }
    if (!loop)
        fine.push_back(c.back());
    float total = 0;
    const size_t fn = fine.size();
    for (size_t i = 0; i + (loop ? 0 : 1) < fn; ++i)
        total += std::hypot(fine[(i + 1) % fn].x - fine[i].x, fine[(i + 1) % fn].z - fine[i].z);
    const int m = std::max(4, int(total / kStep));
    const float st = total / float(loop ? m : m - 1);
    std::vector<V3> p;
    float acc = 0, want = 0;
    for (size_t i = 0; i + (loop ? 0 : 1) < fn && int(p.size()) < m; ++i) {
        const V3 a = fine[i], b = fine[(i + 1) % fn];
        const float l = std::hypot(b.x - a.x, b.z - a.z);
        while (want <= acc + l && int(p.size()) < m) {
            p.push_back(mix(a, b, l > 0 ? (want - acc) / l : 0));
            want += st;
        }
        acc += l;
    }
    while (int(p.size()) < m)
        p.push_back(fine.back());
    for (int s = 0; s < passes; ++s) {
        auto q = p;
        for (int i = loop ? 0 : 1; i < (loop ? m : m - 1); ++i)
            q[size_t(i)] = p[size_t((i + m - 1) % m)] * .25f + p[size_t(i)] * .5f + p[size_t((i + 1) % m)] * .25f;
        p = q;
    }
    if (!keep)
        for (auto& v : p)
            v.y = std::max(3.2f, baseLand(v.x, v.z));
    r.p.resize(size_t(m));
    for (int i = 0; i < m; ++i)
        r.p[size_t(i)].p = p[size_t(i)];
    r.rail.assign(size_t(m), 0);
    r.bridge.assign(size_t(m), 0);
    r.town.assign(size_t(m), 0);
    roads.push_back(std::move(r));
    fixed.push_back(keep);
}
int World::roadNamed(const std::string& n) const {
    for (size_t i = 0; i < roads.size(); ++i)
        if (roads[i].name == n)
            return int(i);
    return -1;
}
World::World() {
    using K = RoadKind;
    auto at = [](float x, float z) { return V3{x, 0, z}; };
    // The city: a warped grid, wide avenues every fourth street
    auto bend = [](float x, float z) {
        const float e = smooth(780, 500, std::max(std::fabs(x), std::fabs(z)));
        return V3{x + 46 * e * std::sin(z / 310) + 24 * e * std::sin(x / 190 + 1), 0,
                  z + 40 * e * std::sin(x / 280 + .6f)};
    };
    static const char* EW[] = {"Barabara ya Kaskazini", "Mtaa wa Tausi",    "Mtaa wa Chui", "Uhuru Avenue",
                               "Mtaa wa Nuru",          "Mtaa wa Biashara", "Moi Avenue",   "Mtaa wa Kanga",
                               "Mtaa wa Ngoma",         "Harambee Avenue",  "Mtaa wa Reli", "Mtaa wa Soko",
                               "Barabara ya Kusini"};
    static const char* NS[] = {"Barabara ya Magharibi", "Mtaa wa Simba",  "Mtaa wa Twiga", "Kenyatta Way",
                               "Mtaa wa Dhahabu",       "Mtaa wa Kahawa", "Tom Mboya Way", "Mtaa wa Tamu",
                               "Mtaa wa Bahari",        "Lamu Way",       "Mtaa wa Mvua",  "Mtaa wa Mto",
                               "Barabara ya Mashariki"};
    for (int k = 0; k < 13; ++k) {
        const float o = -780 + 130 * float(k);
        std::vector<V3> a, b;
        for (int i = -12; i <= 12; ++i) {
            a.push_back(bend(float(i) * 65, o));
            b.push_back(bend(o, float(i) * 65));
        }
        const K kind = k % 3 == 0 ? K::Avenue : K::Street;
        addRoad(EW[k], kind, a, false, false, 4);
        addRoad(NS[k], kind, b, false, false, 4);
    }
    // Down the escarpment to the desert
    addRoad("Rift Descent", K::Highway,
            {at(-780, 0),     at(-1000, 6),    at(-1300, -60),  at(-1650, -20),  at(-1950, 90),   at(-2180, 120),
             at(-2330, 40),   at(-2420, -120), at(-2440, -330), at(-2490, -480), at(-2560, -500), at(-2590, -440),
             at(-2585, -280), at(-2580, -80),  at(-2590, 110),  at(-2630, 200),  at(-2700, 205),  at(-2735, 140),
             at(-2730, -40),  at(-2740, -240), at(-2790, -340), at(-2870, -330), at(-2905, -240), at(-2910, -60),
             at(-2960, 120),  at(-3120, 250),  at(-3400, 330),  at(-3700, 420)},
            false, false, 14);
    addRoad("Jangwa Road", K::Highway,
            {at(-3700, 420), at(-4000, 560), at(-4180, 800), at(-4260, 1100), at(-4230, 1500), at(-4260, 1950),
             at(-4100, 2400), at(-3700, 2780), at(-3200, 2950), at(-2750, 2900), at(-2350, 2980), at(-1950, 3200),
             at(-1500, 3300)});
    addRoad("Southern Highway", K::Highway,
            {at(0, 780), at(10, 1000), at(-60, 1300), at(-260, 1650), at(-300, 2050), at(-520, 2450), at(-900, 2750),
             at(-1180, 3080), at(-1500, 3300)});
    addRoad("Nyanda Road", K::Rural,
            {at(-1500, 3300), at(-1200, 3560), at(-700, 3640), at(-250, 3480), at(200, 3560), at(700, 3400),
             at(1150, 3520), at(1500, 3350), at(1900, 3420), at(2350, 3150), at(2800, 3100), at(3200, 2780),
             at(3420, 2350), at(3560, 1950), at(3700, 1550), at(3780, 1240)});
    addRoad("Coast Highway", K::Highway,
            {at(780, 0), at(980, 20), at(1200, 70), at(1450, 90), at(1800, -20), at(2200, 60), at(2600, 300),
             at(2950, 380), at(3300, 560), at(3560, 660)});
    for (int k = 0; k < 5; ++k) {
        const float o = float(k) * 100;
        std::vector<V3> a, b;
        for (int i = 0; i <= 8; ++i) {
            const float f = float(i) * 62.5f, w = 26 * std::sin(f / 75 + o * .02f),
                        s = 22 * std::sin(f / 90 + o * .03f + 1);
            a.push_back(at(3560 + f * 1.05f, 660 + o * 1.3f + w * smooth(0, 90, f) * smooth(500, 410, f)));
            b.push_back(at(3560 + o * 1.18f + s * smooth(0, 90, f) * smooth(500, 410, f), 660 + f * 1.04f));
        }
        addRoad("Mji " + std::to_string(k + 1), k == 0 ? K::Street : K::Street, a, false, false, 6);
        addRoad("Kichochoro " + std::to_string(k + 1), K::Street, b, false, false, 6);
    }
    addRoad("Pwani Road", K::Rural,
            {at(3914, 660), at(3930, 420), at(3990, 120), at(3950, -250), at(3820, -600), at(3850, -1000),
             at(3760, -1450), at(3500, -1850), at(3150, -2150), at(2780, -2400), at(2400, -2750), at(2000, -2950),
             at(1700, -2960), at(1484, -2990)});
    // The tea-country loop, where the first test drives happened
    static const V3 L[] = {{0, 6, 0},       {0, 4, -160},    {0, 3, -330},    {14, 4, -500},   {80, 7, -640},
                           {210, 12, -700}, {340, 17, -650}, {420, 21, -540}, {520, 25, -470}, {650, 28, -480},
                           {740, 32, -560}, {860, 37, -590}, {960, 41, -520}, {975, 45, -400}, {900, 48, -335},
                           {780, 51, -330}, {700, 54, -318}, {672, 56, -290}, {690, 58, -262}, {760, 60, -248},
                           {880, 62, -240}, {950, 64, -222}, {972, 65, -192}, {950, 67, -164}, {870, 69, -150},
                           {770, 70, -138}, {660, 69, -110}, {600, 66, -40},  {640, 62, 50},   {740, 57, 110},
                           {780, 51, 210},  {710, 46, 300},  {580, 41, 310},  {470, 36, 250},  {370, 30, 260},
                           {310, 25, 350},  {210, 19, 410},  {90, 13, 380},   {20, 9, 270},    {0, 7, 140}};
    std::vector<V3> loop;
    for (V3 v : L)
        loop.push_back(v + V3{700, 232, -3200});
    addRoad("Majani Loop", K::Rural, loop, true, true, 60);
    addRoad("Northern Highway", K::Highway,
            {at(0, -780), at(-20, -1000), at(60, -1300), at(-60, -1620), at(120, -1950), at(90, -2280), at(300, -2560),
             at(560, -2720), at(727, -2905)});
    addRoad("Volcano Road", K::Rural,
            {at(700, -3360),   at(430, -3420),   at(120, -3560),   at(-250, -3480),  at(-620, -3640),  at(-1000, -3560),
             at(-1400, -3760), at(-1850, -3700), at(-2250, -3900), at(-2560, -3800), at(-2750, -3500), at(-2900, -3200),
             at(-3080, -3000), at(-3300, -2750), at(-3420, -2350), at(-3350, -1900), at(-3480, -1450), at(-3430, -950),
             at(-3560, -450),  at(-3620, 0),     at(-3700, 420)});
    addRoad("Mlima Climb", K::Track,
            {at(-2250, -3900), at(-2600, -4150), at(-2900, -4180), at(-3060, -4330), at(-3150, -4560), at(-3300, -4700),
             at(-3420, -4600), at(-3400, -4420), at(-3520, -4330), at(-3660, -4420), at(-3680, -4560)},
            false, false, 14);
    addRoad("Chumvi Track", K::Track,
            {at(-4260, 1100), at(-4600, 1250), at(-4950, 1550), at(-5100, 1950), at(-4800, 2300), at(-4420, 2350),
             at(-4100, 2400)});
    addRoad("Mto Track", K::Track,
            {at(1450, 90), at(1420, 320), at(1330, 560), at(1450, 850), at(1380, 1150), at(1520, 1500), at(1450, 1850),
             at(1600, 2250), at(1480, 2650), at(1560, 3000), at(1500, 3350)});
    addRoad("Lugga Track", K::Track,
            {at(-3560, -450), at(-3900, -620), at(-4250, -520), at(-4650, -700), at(-5000, -480), at(-5150, -100),
             at(-4950, 300), at(-4550, 420), at(-4180, 800)});
    // Water: the big river from the highlands past the city to the sea, and a sandy desert stream you can drive along
    auto course = [&](std::vector<std::array<float, 3>> c) {
        Course r;
        const int n = int(c.size());
        for (int i = 0; i + 1 < n; ++i) {
            auto C = [&](int k) { return c[size_t(std::clamp(k, 0, n - 1))]; };
            for (int q = 0; q < 24; ++q) {
                const float t = float(q) / 24;
                float v[3];
                for (size_t k = 0; k < 3; ++k) {
                    const float a = C(i - 1)[k], b = C(i)[k], d = C(i + 1)[k], e = C(i + 2)[k];
                    v[k] = .5f * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t +
                                  (3 * b - a - 3 * d + e) * t * t * t);
                }
                r.p.push_back({v[0], 0, v[1]});
                r.w.push_back(v[2]);
            }
        }
        rivers.push_back(r);
    };
    course({{1500, -2600, 7},
            {1150, -2300, 8},
            {1250, -1900, 9},
            {1050, -1500, 11},
            {1180, -1050, 13},
            {1100, -600, 15},
            {1190, -200, 16},
            {1120, 250, 17},
            {1400, 700, 18},
            {1330, 1150, 20},
            {1550, 1600, 21},
            {1500, 2100, 23},
            {1900, 2450, 24},
            {2500, 2500, 26},
            {3100, 2150, 28},
            {3700, 2150, 32},
            {4300, 2300, 40},
            {4800, 2300, 50}});
    course({{-3000, -1500, 5},
            {-3400, -1200, 7},
            {-3750, -900, 9},
            {-4050, -560, 11},
            {-4400, -640, 12},
            {-4800, -560, 12},
            {-5080, -250, 11},
            {-5000, 150, 12},
            {-4750, 420, 13},
            {-4700, 760, 16}});
    settleRivers();
    indexRoads();
    findJunctions();
    settleHeights();
    easeHeights();
    frameRoads();
    bake();
    scatter();
}
float World::river(float x, float z, float& level) const {
    float best = 1e9f;
    for (auto& r : rivers)
        for (size_t i = 0; i + 1 < r.p.size(); ++i) {
            const V3 a = r.p[i], b = r.p[i + 1];
            if (std::fabs(x - a.x) > 190 || std::fabs(z - a.z) > 190)
                continue;
            const V3 d{b.x - a.x, 0, b.z - a.z};
            const float t = clamp01(((x - a.x) * d.x + (z - a.z) * d.z) / std::max(1.f, d.x * d.x + d.z * d.z));
            const float l = std::hypot(x - a.x - d.x * t, z - a.z - d.z * t) - mix(r.w[i], r.w[i + 1], t);
            if (l < best) {
                best = l;
                level = mix(a.y, b.y, t);
            }
        }
    return best;
}
const std::vector<World::Ref>& World::cell(float x, float z) const {
    const int i = std::clamp(int((x + kReach) / kHash), 0, hw - 1),
              j = std::clamp(int((z + kReach) / kHash), 0, hw - 1);
    return hash[size_t(j * hw + i)];
}
Spot World::nearest(float x, float z, float within) const {
    Spot s;
    float best = within * within;
    const int c = int(within / kHash) + 1, ci = int((x + kReach) / kHash), cj = int((z + kReach) / kHash);
    for (int ring = 0; ring <= c; ++ring) {
        for (int j = -ring; j <= ring; ++j)
            for (int i = -ring; i <= ring; ++i) {
                if (std::max(std::abs(i), std::abs(j)) != ring)
                    continue;
                const int a = ci + i, b = cj + j;
                if (a < 0 || b < 0 || a >= hw || b >= hw)
                    continue;
                for (auto& r : hash[size_t(b * hw + a)]) {
                    const V3 p = roads[size_t(r.road)].p[size_t(r.i)].p;
                    const float d = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z);
                    if (d < best) {
                        best = d;
                        s.road = r.road;
                        s.i = r.i;
                    }
                }
            }
        if (s.road >= 0 && best < float(ring * ring) * kHash * kHash)
            break;
    }
    if (s.road >= 0) {
        const RoadPoint& r = at(s);
        s.lateral = dot(V3{x - r.p.x, 0, z - r.p.z}, norm(V3{r.right.x, 0, r.right.z}));
    }
    return s;
}
struct World::On {
    int road;
    float d2;
    int i;
    float lat, h, half;
};
float World::land(float x, float z) const {
    const float u = std::clamp((x + kReach) / kCell, 0.f, float(gw) - 1.01f),
                v = std::clamp((z + kReach) / kCell, 0.f, float(gw) - 1.01f);
    const int i = int(u), j = int(v);
    const float a = u - float(i), b = v - float(j);
    const float* p = &g[size_t(j) * size_t(gw) + size_t(i)];
    return mix(mix(p[0], p[1], a), mix(p[gw], p[gw + 1], a), b);
}
float World::clear(float x, float z) const {
    const int i = std::clamp(int((x + kReach) / kCell + .5f), 0, gw - 1),
              j = std::clamp(int((z + kReach) / kCell + .5f), 0, gw - 1);
    return float(gd[size_t(j) * size_t(gw) + size_t(i)]) * .25f;
}
float bumps(float x, float z) {
    return .50f * std::sin(x * .83f + 1.7f * std::sin(z * .31f)) * std::sin(z * .97f + 1.1f * std::sin(x * .43f)) +
           .30f * std::sin(x * 2.3f + z * 1.1f) * std::sin(z * 2.9f - x * .7f) +
           .20f * std::sin(x * 5.3f - z * 2.1f) * std::sin(z * 4.7f + x * 1.9f);
}
float World::probe(float px, float pz, Ground* out) const {
    float off = 1e9f;
    On on[8];
    int n = 0;
    for (auto& r : cell(px, pz)) {
        const V3 q = roads[size_t(r.road)].p[size_t(r.i)].p;
        const float d2 = (q.x - px) * (q.x - px) + (q.z - pz) * (q.z - pz);
        int k = 0;
        while (k < n && on[k].road != r.road)
            ++k;
        if (k == n) {
            if (n == 8)
                continue;
            on[n++] = {r.road, 1e18f, 0, 0, 0, 0};
        }
        if (d2 < on[k].d2) {
            on[k].d2 = d2;
            on[k].i = r.i;
        }
    }
    float sw = 0, sh = 0, top = 0, out2 = 1e9f;
    int bestK = -1;
    bool town = false;
    for (int k = 0; k < n; ++k) {
        const Road& r = roads[size_t(on[k].road)];
        const RoadPoint& a = r.at(on[k].i);
        const V3 flat = norm(V3{a.dir.x, 0, a.dir.z});
        float f = ((px - a.p.x) * flat.x + (pz - a.p.z) * flat.z) / kStep;
        const bool end = !r.loop && ((on[k].i == 0 && f < 0) || (on[k].i == int(r.p.size()) - 1 && f > 0));
        const float past = end ? std::fabs(f) * kStep : 0;
        if (end)
            f = 0;
        f = std::clamp(f, -1.f, 1.f);
        const RoadPoint& b = r.at(on[k].i + (f >= 0 ? 1 : -1));
        const float t = std::fabs(f);
        const V3 c = mix(a.p, b.p, t), rt = norm(V3{a.right.x, 0, a.right.z});
        const float lat = (px - c.x) * rt.x + (pz - c.z) * rt.z, half = r.half,
                    al = std::max(std::fabs(lat), past > half ? past : 0.f);
        on[k].lat = lat;
        on[k].half = half;
        const float e = al - half;
        on[k].h = c.y - std::clamp(lat, -half - 1.4f, half + 1.4f) * mix(a.bank, b.bank, t);
        const float reach = r.bridge[size_t(on[k].i)] ? .8f : 13.f;
        const float w = e <= 1.4f ? 1.f : 1 - smooth(1.4f, 1.4f + reach, e);
        if (w <= 0)
            continue;
        // Continuous everywhere, so crossing from one road to another never makes a step.
        const float ww = w * w * w * std::exp(-2.2f * std::max(0.f, e)) + 1e-12f;
        sw += ww;
        sh += ww * on[k].h;
        top = std::max(top, w);
        if (e < out2) {
            out2 = e;
            bestK = k;
            town = r.kind == RoadKind::Avenue || r.kind == RoadKind::Street;
        }
    }
    float h = top < 1 ? land(px, pz) : 0;
    if (sw > 0) {
        float rh = sh / sw;
        if (out2 > 1.4f && !town)
            rh -= .35f * (1 - std::exp(-(out2 - 1.4f) * .5f));
        h = mix(h, rh, top);
        if (town && out2 > .1f)
            h += .13f * smooth(.10f, .30f, out2) * smooth(7, 4.5f, out2);
    }
    if (out && bestK >= 0) {
        out->lateral = on[bestK].lat;
        out->along = float(on[bestK].i);
        out->half = on[bestK].half;
        out->road = out2 < .3f;
        off = out2;
        const RoadKind rk = roads[size_t(on[bestK].road)].kind;
        out->surface = out2 < .3f         ? (rk == RoadKind::Track ? Surface::Murram : Surface::Tarmac)
                       : town && out2 < 5 ? Surface::Paving
                                          : Surface::Grass;
    }
    if (out)
        out->rough = off; // metres from the edge, until ground() has made bumps of it
    return h;
}
Ground World::ground(float x, float z) const {
    Ground o;
    o.height = probe(x, z, &o);
    const float e = .4f, hx = probe(x + e, z, nullptr) - probe(x - e, z, nullptr),
                hz = probe(x, z + e, nullptr) - probe(x, z - e, nullptr);
    o.normal = norm({-hx, 2 * e, -hz});
    const bool onBridge = o.road && o.surface != Surface::Murram;
    if (o.surface == Surface::Grass) {
        const V3 b = biome(x, z);
        if (b.x > .5f || coastTown(x, z) > .6f)
            o.surface = Surface::Paving;
        else if (b.y > .5f)
            o.surface = saltAt(x, z) > .5f ? Surface::Salt : Surface::Sand;
        else if (x > shore(z) - 60)
            o.surface = Surface::Sand;
    }
    if (x > shore(z) - 60 && o.height < kSea)
        o.water = kSea - o.height;
    if (shoreGap(x, z) < 8) {
        float level = 0;
        if (river(x, z, level) < 6 && level > o.height && !onBridge)
            o.water = std::max(o.water, level - o.height);
    }
    switch (o.surface) {
    case Surface::Tarmac:
        o.grip = 1;
        o.drag = .012f;
        break;
    case Surface::Paving:
        o.grip = .95f;
        o.drag = .015f;
        break;
    case Surface::Murram:
        o.grip = .78f;
        o.drag = .022f;
        break;
    case Surface::Salt:
        o.grip = .80f;
        o.drag = .016f;
        break;
    case Surface::Sand:
        o.grip = .60f;
        o.drag = .070f;
        break;
    default:
        o.grip = .64f;
        o.drag = .045f;
    }
    if (o.water > .05f) {
        o.surface = Surface::Water;
        o.grip = .58f;
        o.drag = .03f + .16f * std::min(1.f, o.water);
    }
    // No road is perfectly smooth, and its edge is where the land starts to come through
    const float land = o.surface == Surface::Paving ? .006f
                       : o.surface == Surface::Salt ? .010f
                       : o.surface == Surface::Sand ? .022f
                                                    : .026f,
                worn =
                    smooth(-.2f, .8f, std::sin(x * .021f + 2 * std::sin(z * .013f)) * std::sin(z * .026f - x * .009f)),
                road = o.surface == Surface::Murram ? .013f + .006f * worn
                                                    : .006f + .007f * worn; // mended, here and there
    o.rough = mix(road, std::max(road, land), smooth(-.8f, 5, o.rough));
    return o;
}
float World::height(float x, float z) const {
    return probe(x, z, nullptr);
}
void World::bake() {
    gw = int(2 * kReach / kCell) + 1;
    g.assign(size_t(gw) * size_t(gw), 0);
    gd.assign(g.size(), 255);
    std::vector<float> sw(g.size(), 0), sh(g.size(), 0), near2(g.size(), 1e9f);
    for (auto& r : roads)
        for (size_t i = 0; i < r.p.size(); i += 2) {
            const V3 p = r.p[i].p;
            const bool br = r.bridge[i];
            const float R = br ? 30.f : 110.f;
            const int c = int(R / kCell), ci = int((p.x + kReach) / kCell), cj = int((p.z + kReach) / kCell);
            for (int z = std::max(0, cj - c); z <= std::min(gw - 1, cj + c); ++z)
                for (int x = std::max(0, ci - c); x <= std::min(gw - 1, ci + c); ++x) {
                    const float dx = float(x) * kCell - kReach - p.x, dz = float(z) * kCell - kReach - p.z,
                                d2 = dx * dx + dz * dz + 4;
                    const size_t k = size_t(z) * size_t(gw) + size_t(x);
                    const float e = std::sqrt(d2) - r.half;
                    near2[k] = std::min(near2[k], br ? 1e8f : e);
                    gd[k] = std::min<int>(gd[k], int(std::clamp(e, 0.f, 40.f) * 4));
                    if (br)
                        continue;
                    const float w = 1 / (d2 * d2);
                    sw[k] += w;
                    sh[k] += w * p.y;
                }
        }
    std::vector<float> wet(g.size(), 1e9f), wetLevel(g.size(), 0);
    for (auto& r : rivers)
        for (size_t i = 0; i + 1 < r.p.size(); ++i)
            for (int q = 0; q < 6; ++q) {
                const float t = float(q) / 6, w = mix(r.w[i], r.w[i + 1], t);
                const V3 p = mix(r.p[i], r.p[i + 1], t);
                const int c = int((w + 62) / kCell), ci = int((p.x + kReach) / kCell), cj = int((p.z + kReach) / kCell);
                for (int z = std::max(0, cj - c); z <= std::min(gw - 1, cj + c); ++z)
                    for (int x = std::max(0, ci - c); x <= std::min(gw - 1, ci + c); ++x) {
                        const size_t k = size_t(z) * size_t(gw) + size_t(x);
                        const float d =
                            std::hypot(float(x) * kCell - kReach - p.x, float(z) * kCell - kReach - p.z) - w;
                        if (d < wet[k])
                            wet[k] = d, wetLevel[k] = p.y;
                    }
            }
    gr.resize(g.size());
    for (size_t k = 0; k < g.size(); ++k)
        gr[k] = (unsigned char)std::clamp(wet[k], 0.f, 255.f);
    auto band = [&](int a, int b) {
        for (int j = a; j < b; ++j)
            for (int i = 0; i < gw; ++i) {
                const size_t k = size_t(j) * size_t(gw) + size_t(i);
                const float x = float(i) * kCell - kReach, z = float(j) * kCell - kReach;
                float h = baseLand(x, z);
                const float c = std::max(cityAt(x, z), coastTown(x, z));
                if (sw[k] > 0)
                    h = mix(sh[k] / sw[k] - .3f * (1 - c), h, smooth(c > .3f ? 40 : 10, c > .3f ? 90 : 105, near2[k]));
                h += smooth(12, 40, std::min(near2[k], 90.f)) * .9f * (1 - c) * (vnoise(x / 9, z / 9) - .5f);
                if (wet[k] < 60) { // carve the bed and shape the banks; the sea floor is already low enough
                    const float d = wet[k], level = wetLevel[k];
                    const float banks = h > level - 1 ? std::max(h, level + .5f) : h;
                    h = std::min(banks,
                                 mix(level - 1.5f - .9f * smooth(0, -12, d), banks, smooth(-3, x < 0 ? 26 : 34, d)));
                }
                g[k] = h;
            }
    };
    std::vector<std::thread> t;
    const int n = 4;
    for (int k = 0; k < n; ++k)
        t.emplace_back(band, gw * k / n, gw * (k + 1) / n);
    for (auto& q : t)
        q.join();
}

static Stuff stuffOf(ThingKind k) {
    switch (k) {
    case ThingKind::Pole:
    case ThingKind::Lamp:
    case ThingKind::Billboard:
    case ThingKind::Fuel:
    case ThingKind::Container:
    case ThingKind::Tank:
        return Stuff::Steel;
    case ThingKind::Shed:
    case ThingKind::Warehouse: // sheets of iron
        return Stuff::Panel;
    case ThingKind::Fence:
        return Stuff::Wood;
    case ThingKind::Acacia:
    case ThingKind::Palm:
    case ThingKind::Baobab:
    case ThingKind::Cactus:
    case ThingKind::Mango:
    case ThingKind::Cedar:
        return Stuff::Tree;
    default:
        return Stuff::Stone;
    }
}
void World::solids(V3 at, float within, std::vector<Solid>& out) const {
    out.clear();
    for (int tz = tileOf(at.z - within - 26); tz <= tileOf(at.z + within + 26); ++tz)
        for (int tx = tileOf(at.x - within - 26); tx <= tileOf(at.x + within + 26); ++tx)
            for (const Thing& t : things(tx, tz)) {
                Solid s;
                s.stuff = stuffOf(t.kind);
                if (t.kind == ThingKind::Landmark) { // several things in one, each solid by itself
                    s.z = {std::sin(t.face), 0, std::cos(t.face)};
                    s.x = {s.z.z, 0, -s.z.x};
                    s.top = t.o.y + t.h;
                    const Landmark& m = landmarks()[t.seed];
                    const std::vector<Footing> posts = {{-t.w, 0, 1.5f, 1.5f}, {t.w, 0, 1.5f, 1.5f}};
                    for (const Footing& p : m.mark == Mark::Gate ? posts : m.solid) {
                        s.o = t.o + s.x * p.x + s.z * p.z;
                        s.w = p.w;
                        s.d = p.d;
                        s.round = p.round;
                        s.top = t.o.y + (p.h > 0 ? p.h : t.h);
                        if (std::hypot(s.o.x - at.x, s.o.z - at.z) <= within + std::hypot(p.w, p.d))
                            out.push_back(s);
                    }
                    continue;
                }
                s.o = t.o;
                s.top = t.o.y + t.h;
                s.w = t.w;
                s.d = t.d;
                switch (t.kind) {
                case ThingKind::Bush:
                case ThingKind::Fern:
                case ThingKind::Banana:
                case ThingKind::Dhow:
                case ThingKind::Sign:
                case ThingKind::Laundry:
                case ThingKind::Pitch:
                    continue;
                case ThingKind::Fuel: // you can drive under the roof; only its two pumps are solid
                    s.w = 1.6f;
                    s.d = .5f;
                    break;
                case ThingKind::Hut:
                case ThingKind::Cedar:
                case ThingKind::Rock:
                case ThingKind::Baobab:
                    s.round = true;
                    break;
                case ThingKind::Acacia:
                case ThingKind::Palm:
                case ThingKind::Cactus:
                case ThingKind::Mango:
                    s.w = .28f;
                    s.round = true;
                    break;
                case ThingKind::Pole:
                case ThingKind::Lamp:
                    s.w = .14f;
                    s.round = true;
                    break;
                case ThingKind::Billboard:
                    s.w = .35f;
                    s.round = true;
                    break;
                default:
                    break;
                }
                if (std::hypot(t.o.x - at.x, t.o.z - at.z) > within + (s.round ? s.w : std::hypot(s.w, s.d)))
                    continue;
                s.z = {std::sin(t.face), 0, std::cos(t.face)};
                s.x = {s.z.z, 0, -s.z.x};
                out.push_back(s);
            }
}
